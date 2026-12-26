#include "plugins/acquisition/source.h"

#include <QDebug>
#include <QJsonArray>
#include <QJsonValue>
#include <QSet>
#include <algorithm>
#include <chrono>

namespace yggdrasil {
namespace {

// A device that works for so long can be started again without a pause.
constexpr int kGoodWork = 60;

// Seconds before a device is started by itself: at once, after 1, 2, 4 ... 60 s
int StartDelay(int tries) {
  if (tries == 0) return 0;
  return tries > 6 ? 60 : 1 << (tries - 1);
}

// For example "12 s", "3 min 20 s" or "2 days 4 h 12 min"
QString TimeText(qint64 seconds) {
  const qint64 minutes = seconds / 60;
  const qint64 hours = minutes / 60;
  const qint64 days = hours / 24;
  if (minutes == 0) return QString("%1 s").arg(seconds);
  if (hours == 0) return QString("%1 min %2 s").arg(minutes).arg(seconds % 60);
  QString text;
  if (days == 1) text = "1 day ";
  if (days > 1) text = QString("%1 days ").arg(days);
  return text + QString("%1 h %2 min").arg(hours % 24).arg(minutes % 60);
}

// For example "250 Hz". A stream of events has no fixed rate.
QString RateText(double rate) {
  return rate == 0 ? "Irregular" : QString::number(rate) + " Hz";
}

// The names that the window shows, a channel can have none.
QStringList ShownNames(QStringList names) {
  names.removeAll("");
  return names;
}

QSet<QString> ToSet(const QStringList& names) {
  return QSet<QString>(names.begin(), names.end());
}

QJsonObject ToJson(const StreamDescription& stream) {
  return {{"rate", stream.rate},
          {"channelCount", stream.channel_count},
          {"format", stream.format},
          {"names", QJsonArray::fromStringList(stream.names)},
          {"units", QJsonArray::fromStringList(stream.units)},
          {"types", QJsonArray::fromStringList(stream.types)}};
}

StreamDescription FromJson(const QJsonValue& json) {
  StreamDescription stream;
  stream.rate = json["rate"].toDouble();
  stream.channel_count = json["channelCount"].toInt();
  stream.format = static_cast<lsl::channel_format_t>(json["format"].toInt());
  stream.names = json["names"].toVariant().toStringList();
  stream.units = json["units"].toVariant().toStringList();
  stream.types = json["types"].toVariant().toStringList();
  return stream;
}

}  // namespace

Source::Source(const QJsonObject& description, const QHostAddress& address,
               QObject* parent)
    : QObject(parent),
      description_(description),
      name_(description["name"].toString()),
      type_(description["type"].toString()),
      kind_(description["kind"].toString()),
      address_(address),
      // Agents give every device an id.
      has_agent_(description.contains("id")),
      state_(description["state"].toString()),
      error_(description["reason"].toString()),
      source_id_(description["source_id"].toString()) {
  lost_timer_.setSingleShot(true);
  connect(&lost_timer_, &QTimer::timeout, this, &Source::OnChange);
  start_timer_.setSingleShot(true);
  connect(&start_timer_, &QTimer::timeout, this, [this] {
    // Much can change during the pause.
    if (!needs_start()) return;
    ++tries_;
    RequestStart();
  });
  for (const QJsonValue& value : description["settings"].toArray()) {
    const QJsonObject setting = value.toObject();
    const QString kind = setting["kind"].toString();
    const bool known = kind == "one" || kind == "many";
    if (known && !setting["options"].toArray().isEmpty()) {
      settings_.append(new Setting(setting, this));
      connect(settings_.last(), &Setting::chosenChanged, this, [this] {
        refusal_.clear();
        OnChange();
      });
    } else {
      qWarning() << "Cannot show this setting of" << name_ << setting;
    }
  }
}

Source::Source(const LslAnswer& stream, const QHostAddress& address,
               QObject* parent)
    : Source(QJsonObject{{"name", stream.name},
                         {"type", stream.type},
                         {"kind", "LSL stream"},
                         {"state", "streaming"}},
             address, parent) {
  uid_ = stream.uid;
  source_id_ = stream.source_id;
  stream_.rate = stream.rate;
  stream_.channel_count = stream.channel_count;
}

QString Source::address() const {
  const bool here = address_ == QHostAddress::LocalHost;
  return here ? "this computer" : address_.toString();
}

QString Source::state_name() const {
  if (lost_) {
    if (!refusal_.isEmpty()) return "Lost, start refused";
    if (no_data()) return "No data";
    if (can_start()) return "Lost, ready";
    if (contact_ && (started() || needs_start())) return "Lost, starting";
    // Another computer has to start a device that is only connected here.
    if (!contact_ || state_ == "ready") return "Lost, searching";
    return "Lost, " + state_;
  }
  // Only the agent knows when the device has stopped.
  if (started() && waiting_) return "Stopping";
  if (state_ == "streaming" && !receiving()) {
    if (in_use()) return "Starting";
    return has_agent_ ? "Streaming, not connected" : "Ready";
  }
  if (state_ == "streaming" && !warning_.isEmpty()) return "Streaming, changed";
  return state_.left(1).toUpper() + state_.mid(1);
}

bool Source::receiving() const {
  if (receiver_ == nullptr || !receiver_->receiving()) return false;
  // Without contact nobody knows why a rare stream is silent.
  return contact_ || !receiver_->rare();
}

QString Source::streaming_time() const {
  if (!receiving() || waiting_) return "";
  return TimeText(receiver_->seconds());
}

QString Source::lost_time() const {
  return lost_ ? TimeText(lost_time_.elapsed() / 1000) : "";
}

bool Source::no_data() const {
  return lost_ && contact_ && receiver_ != nullptr && receiver_->silent();
}

QString Source::lost_hint() const {
  if (no_data()) {
    if (!receiver_->connected()) {
      return QString(
                 "This computer cannot connect to it. A firewall can block the "
                 "ports %1 to %2.")
          .arg(kFirstLslPort)
          .arg(kLastLslPort);
    }
    const QString hint = "It answers, but no samples come from it.";
    return started_here_ ? hint + " Stop and Start can help." : hint;
  }
  if (stopping_) return "It will be stopped when it comes back.";
  if (!refusal_.isEmpty()) return "Acquisition keeps trying to start it.";
  if (can_start()) {
    return "Click Start to start it again with the same settings.";
  }
  if (started_here_ && !start_again_) {
    return "It will wait for Start when it comes back.";
  }
  if (started_here_) {
    return "It will start again with the same settings when it comes back.";
  }
  return "It will be connected again when it comes back.";
}

bool Source::can_start() const {
  // A lost device is started by itself or by the computer that has started it.
  const bool waits_for_user = !lost_ || (started_here_ && !start_again_);
  return has_agent_ && contact_ && state_ == "ready" && !waiting_ &&
         waits_for_user;
}

bool Source::can_stop() const {
  return has_agent_ && contact_ && started() && !waiting_ &&
         (!lost_ || no_data());
}

bool Source::can_connect() const {
  return state_ == "streaming" && !started_here_ && (!lost_ || no_data());
}

void Source::set_connected(bool connected) {
  // Somebody else has started it, so its settings are not known before.
  if (connected) ExpectSettings();
  connected_ = connected;
  UpdateReceiver();
  OnChange();
  if (!contact_ && !in_use()) emit abandoned();
}

QString Source::rate() const { return RateText(stream_.rate); }

QStringList Source::channel_names() const { return ShownNames(stream_.names); }

QString Source::old_rate() const { return RateText(old_stream().rate); }

QStringList Source::old_channel_names() const {
  return ShownNames(old_stream().names);
}

void Source::Update(const QJsonObject& description,
                    const QHostAddress& address) {
  description_ = description;
  const QString state = description["state"].toString();
  const QString source_id = description["source_id"].toString();
  // Every start of the device makes a new stream.
  const bool same =
      state == state_ && source_id == source_id_ && address == address_;
  if (!same || !contact_) {
    const bool returned = !contact_;
    const bool was_started = started();
    // Its old data has ended. When somebody here wants it, it is lost until the
    // new data comes.
    lost_ = lost_ || state_ == "streaming";
    if (returned ||
        (receiver_ != nullptr && receiver_->seconds() >= kGoodWork)) {
      tries_ = 0;
    }
    state_ = state;
    source_id_ = source_id;
    address_ = address;
    refusal_.clear();
    if (!started()) {
      const bool stopped = stopping_ || description["stoppedByUser"].toBool();
      // A device that has not worked here after Start is not started again.
      if (stopped || !lost_) started_here_ = connected_ = false;
      stopping_ = false;
    }
    waiting_ = stopping_;
    OnContact(same);
    // Nobody knows if an earlier Stop has arrived. Before the start of the
    // device it was not sent at all.
    if (stopping_ && (returned || !was_started)) emit stopRequested();
    if (needs_start()) StartLater();
  }
  // It can change when the state stays the same.
  const QString error = description["reason"].toString();
  if (error != error_) {
    error_ = error;
    OnChange();
  }
  // Before Start the user chooses the settings, after it only the device knows
  // them, because another computer could have started it.
  if (!started()) return;
  for (const QJsonValue& value : description["settings"].toArray()) {
    for (Setting* setting : settings_) {
      if (setting->id() == value["id"].toString()) {
        setting->set_value(value["value"]);
      }
    }
  }
}

void Source::Update(const LslAnswer& stream, const QHostAddress& address) {
  const bool same = stream.uid == uid_ && address == address_;
  if (same && contact_) return;
  uid_ = stream.uid;
  address_ = address;
  // When somebody here wants its data, the data shows what has changed.
  if (!in_use()) {
    stream_.rate = stream.rate;
    stream_.channel_count = stream.channel_count;
  }
  OnContact(same);
}

void Source::LoseContact() {
  if (!contact_) return;
  contact_ = false;
  // The answer will not come any more.
  waiting_ = false;
  refusal_.clear();
  if (receiver_ != nullptr) receiver_->LoseContact();
  OnChange();
}

void Source::Refuse(const QString& reason) {
  // When another computer was faster, its Start is already visible here and the
  // reason is not needed.
  if (tries_ > 0 && !stopping_) {
    // The user has not clicked Start now, so the data is still wanted.
    if (needs_start()) {
      refusal_ = reason;
      StartLater();
    }
  } else {
    started_here_ = false;
    UpdateReceiver();
    if (waiting_) refusal_ = reason;
    waiting_ = false;
  }
  OnChange();
}

void Source::set_start_again(bool start_again) {
  start_again_ = start_again;
  if (lost_) refusal_.clear();
  if (needs_start()) start_timer_.start(0);
  OnChange();
}

QJsonObject Source::Save() const {
  QJsonArray settings;
  for (const Setting* setting : settings_) settings.append(setting->Save());
  QJsonObject saved{
      {"description", description_},  {"address", address_.toString()},
      {"settings", settings},         {"stream", ToJson(stream_)},
      {"warning", warning_},          {"warningHint", warning_hint_},
      {"startedHere", started_here_}, {"connected", connected_},
      {"stopping", stopping_},
  };
  if (expected_stream_) saved["expectedStream"] = ToJson(*expected_stream_);
  return saved;
}

void Source::Restore(const QJsonObject& saved) {
  // The same description has the same settings.
  for (qsizetype i = 0; i < settings_.size(); ++i) {
    settings_[i]->Restore(saved["settings"][i].toObject());
  }
  stream_ = FromJson(saved["stream"]);
  if (saved.contains("expectedStream")) {
    expected_stream_ = FromJson(saved["expectedStream"]);
  }
  warning_ = saved["warning"].toString();
  warning_hint_ = saved["warningHint"].toString();
  started_here_ = saved["startedHere"].toBool();
  connected_ = saved["connected"].toBool();
  stopping_ = saved["stopping"].toBool();
  LoseContact();
}

void Source::start() {
  if (!can_start()) return;
  // A lost device gets the same settings as before.
  if (!lost_) ExpectSettings();
  waiting_ = true;
  started_here_ = true;
  tries_ = 0;
  refusal_.clear();
  OnChange();
  RequestStart();
}

void Source::stop() {
  if (contact_ && !started() && !start_sent()) {
    // It does not work, so there is no answer to wait for.
    stopSearching();
    return;
  }
  stopping_ = true;
  waiting_ = contact_;
  OnChange();
  // Otherwise Update() sends it later.
  if (contact_ && started()) emit stopRequested();
}

void Source::stopSearching() {
  started_here_ = false;
  stopping_ = false;
  refusal_.clear();
  set_connected(false);
}

void Source::acceptSettings() {
  ExpectSettings();
  if (has_agent_) {
    // Its settings can be newer than its last data, so the next data counts.
    expected_stream_.reset();
  } else {
    expected_stream_ = stream_;
  }
  warning_.clear();
  OnChange();
}

void Source::ExpectSettings() {
  for (Setting* setting : settings_) setting->Expect();
}

void Source::RequestStart() {
  QJsonObject values;
  for (const Setting* setting : settings_) {
    values.insert(setting->id(), setting->expected_value());
  }
  emit startRequested(values);
}

void Source::StartLater() {
  start_timer_.start(std::chrono::seconds(StartDelay(tries_)));
}

void Source::OnContact(bool same_stream) {
  if (same_stream && receiver_ != nullptr) {
    const qint64 time = lost_time_.isValid() ? lost_time_.elapsed() : 0;
    receiver_->ReturnContact(std::chrono::milliseconds(time));
  } else {
    UpdateReceiver();
  }
  contact_ = true;
  OnChange();
}

void Source::UpdateReceiver() {
  receiver_.reset();
  // An LSL stream always has a uid, a device tells the source_id of its stream.
  const QString id = uid_.isEmpty() ? source_id_ : uid_;
  if (id.isEmpty() || !in_use()) return;
  receiver_ = std::make_unique<StreamReceiver>(id, address_);
  connect(receiver_.get(), &StreamReceiver::changed, this, &Source::OnChange);
  connect(receiver_.get(), &StreamReceiver::ended, this, &Source::streamEnded);
}

void Source::UpdateWarning() {
  if (!in_use()) {
    stream_.names.clear();
    expected_stream_.reset();
    warning_.clear();
  }
  // Only the data shows what the source really does.
  if (!receiving()) return;

  stream_ = receiver_->description();
  const bool same_settings =
      std::none_of(settings_.begin(), settings_.end(),
                   [](const Setting* setting) { return setting->changed(); });
  if (same_settings && !expected_stream_) expected_stream_ = stream_;
  warning_hint_.clear();
  if (same_settings && stream_ == expected_stream_) {
    if (!warning_.isEmpty()) {
      warning_ = "It had different settings for some time";
    }
    return;
  }
  warning_ = expected_stream_ ? "It came back with different settings"
                              : "It started with different settings";
  // The window shows the settings of a device and these three of an LSL stream.
  const bool shown =
      has_agent_
          ? !same_settings
          : rate() != old_rate() || channel_count() != old_channel_count() ||
                ToSet(channel_names()) != ToSet(old_channel_names());
  if (!shown) {
    warning_hint_ =
        "The difference is not shown here. It can be a unit or the order of "
        "the channels.";
  }
}

void Source::OnChange() {
  const bool broken =
      !contact_ || (receiver_ != nullptr && receiver_->silent());
  lost_ = in_use() && !waiting_ && !receiving() && (lost_ || broken);
  if (lost_) {
    if (!lost_time_.isValid()) lost_time_.start();
    // Until the next full second
    lost_timer_.start(1000 - lost_time_.elapsed() % 1000);
  } else {
    lost_time_.invalidate();
    lost_timer_.stop();
  }
  UpdateWarning();
  emit changed();
}

}  // namespace yggdrasil
