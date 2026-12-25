#include "plugins/acquisition/source.h"

#include <QDebug>
#include <QJsonArray>
#include <QJsonValue>

namespace yggdrasil {
namespace {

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

}  // namespace

Source::Source(const QJsonObject& description, const QHostAddress& address,
               QObject* parent)
    : QObject(parent),
      name_(description["name"].toString()),
      type_(description["type"].toString()),
      kind_(description["kind"].toString()),
      address_(address),
      // Agents give every device an id.
      has_agent_(description.contains("id")),
      state_(description["state"].toString()),
      source_id_(description["source_id"].toString()) {
  for (const QJsonValue& value : description["settings"].toArray()) {
    const QJsonObject setting = value.toObject();
    const QString kind = setting["kind"].toString();
    const bool known = kind == "one" || kind == "many";
    if (known && !setting["options"].toArray().isEmpty()) {
      settings_.append(new Setting(setting, this));
      connect(settings_.last(), &Setting::chosenChanged, this, [this] {
        refusal_.clear();
        emit changed();
      });
    } else {
      qWarning() << "Cannot show this setting of" << name_ << setting;
    }
  }
}

Source::Source(const LslAnswer& stream, const QHostAddress& address,
               QObject* parent)
    : QObject(parent),
      name_(stream.name),
      type_(stream.type),
      kind_("LSL stream"),
      address_(address),
      has_agent_(false),
      uid_(stream.uid),
      rate_(RateText(stream.rate)),
      channel_count_(stream.channel_count),
      state_("streaming"),
      source_id_(stream.source_id) {}

QString Source::address() const {
  const bool here = address_ == QHostAddress::LocalHost;
  return here ? "this computer" : address_.toString();
}

QString Source::state_name() const {
  // Only the agent knows when the device has stopped.
  if (working() && waiting_) return "Stopping";
  if (state_ == "streaming" && !receiving()) {
    if (started_here_ || connected_) return "Starting";
    return has_agent_ ? "Streaming, not connected" : "Ready";
  }
  return state_.left(1).toUpper() + state_.mid(1);
}

bool Source::receiving() const {
  return receiver_ != nullptr && receiver_->receiving();
}

QString Source::streaming_time() const {
  if (!receiving() || waiting_) return "";
  return TimeText(receiver_->seconds());
}

bool Source::can_start() const {
  return has_agent_ && state_ == "ready" && !waiting_;
}

void Source::set_connected(bool connected) {
  connected_ = connected;
  UpdateReceiver();
  emit changed();
}

QStringList Source::channel_names() const {
  return receiver_ != nullptr ? receiver_->channel_names() : QStringList();
}

void Source::Update(const QJsonObject& description) {
  const QString state = description["state"].toString();
  const QString source_id = description["source_id"].toString();
  if (state != state_ || source_id != source_id_) {
    state_ = state;
    source_id_ = source_id;
    waiting_ = false;
    refusal_.clear();
    if (!working()) started_here_ = connected_ = false;
    // Every start of the device makes a new stream.
    UpdateReceiver();
    emit changed();
  }
  // Before Start the user chooses the settings, after it only the device knows
  // them, because another computer could have started it.
  if (!working()) return;
  for (const QJsonValue& value : description["settings"].toArray()) {
    for (Setting* setting : settings_) {
      if (setting->id() == value["id"].toString()) {
        setting->set_value(value["value"]);
      }
    }
  }
}

void Source::Refuse(const QString& reason) {
  started_here_ = false;
  UpdateReceiver();
  // When another computer was faster, its Start is already visible here and the
  // reason is not needed.
  if (waiting_) refusal_ = reason;
  waiting_ = false;
  emit changed();
}

void Source::start() {
  if (!can_start()) return;
  QJsonObject values;
  for (const Setting* setting : settings_) {
    values.insert(setting->id(), setting->value());
  }
  waiting_ = true;
  started_here_ = true;
  refusal_.clear();
  emit changed();
  emit startRequested(values);
}

void Source::stop() {
  if (!can_stop()) return;
  waiting_ = true;
  emit changed();
  emit stopRequested();
}

void Source::UpdateReceiver() {
  receiver_.reset();
  // An LSL stream always has a uid, a device tells the source_id of its stream.
  const QString id = uid_.isEmpty() ? source_id_ : uid_;
  if (id.isEmpty() || !(started_here_ || connected_)) return;
  receiver_ = std::make_unique<StreamReceiver>(id, address_);
  connect(receiver_.get(), &StreamReceiver::changed, this, &Source::changed);
}

}  // namespace yggdrasil
