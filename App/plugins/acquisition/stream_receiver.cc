#include "plugins/acquisition/stream_receiver.h"

#include <QNetworkDatagram>
#include <QRegularExpression>
#include <algorithm>
#include <tuple>
#include <utility>

#include "common/messages.h"
#include "plugins/acquisition/lsl_messages.h"

namespace yggdrasil {
namespace {

constexpr std::chrono::seconds kQuestionInterval(1);

// About 50 times per second
constexpr std::chrono::milliseconds kSampleInterval(20);

// The limit of the silence when there is contact. Without contact it is
// shorter, so a broken network never looks like a stream without samples.
constexpr std::chrono::seconds kSampleSilence = kSilenceLimit + kAliveInterval;

// After a break the network sends the lost samples again. It tries after longer
// and longer pauses, so they can come as late as the break was long, but not
// later than after this time.
constexpr std::chrono::minutes kLongestPause(2);

// The old connection has this time in addition. 5 s pass before a break is
// noticed, and 5 s more are for the way.
constexpr std::chrono::seconds kRenewalTime = 2 * kSilenceLimit;

// How many seconds of samples wait when the network or this program stops for
// a moment. It is the usual value of LSL.
constexpr double kBufferTime = 360;

// How many samples can wait. The room for them takes 100 MB, so fast streams,
// for example sound, have less time.
constexpr double kBufferSize = 360 * 16000;

// Returns null when LSL cannot receive such a stream.
std::unique_ptr<lsl::stream_inlet> MakeInlet(QString description,
                                             const QHostAddress& address) {
  // The stream leaves its address empty.
  const QRegularExpression field("<v4address */>|<v4address>.*</v4address>");
  description.replace(field,
                      "<v4address>" + address.toString() + "</v4address>");
  const auto info = lsl::stream_info::from_xml(description.toStdString());
  // The rate of events is 0.
  const double rate = std::max(1.0, info.nominal_srate());
  const double time = std::min(kBufferTime, kBufferSize / rate);
  // LSL must not go on with a new stream by itself, because it would not see
  // that the description has changed.
  auto inlet = std::make_unique<lsl::stream_inlet>(
      info, static_cast<int>(time), /*max_chunklen=*/0, /*recover=*/false);
  if (inlet->handle() == nullptr) return nullptr;
  return inlet;
}

StreamDescription ReadDescription(lsl::stream_info info) {
  StreamDescription description;
  description.rate = info.nominal_srate();
  description.channel_count = info.channel_count();
  description.format = info.channel_format();
  lsl::xml_element channel = info.desc().child("channels").child("channel");
  for (; !channel.empty(); channel = channel.next_sibling("channel")) {
    description.names += QString::fromUtf8(channel.child_value("label"));
    description.units += QString::fromUtf8(channel.child_value("unit"));
    description.types += QString::fromUtf8(channel.child_value("type"));
  }
  return description;
}

}  // namespace

bool operator==(const StreamDescription& a, const StreamDescription& b) {
  return std::tie(a.rate, a.channel_count, a.format, a.names, a.units,
                  a.types) ==
         std::tie(b.rate, b.channel_count, b.format, b.names, b.units, b.types);
}

StreamReceiver::StreamReceiver(const QString& id, const QHostAddress& address)
    : id_(id), address_(address) {
  connect(&socket_, &QUdpSocket::readyRead, this, &StreamReceiver::ReadAnswers);
  socket_.bind(QHostAddress::AnyIPv4);
  connect(&question_timer_, &QTimer::timeout, this, &StreamReceiver::Ask);
  connect(&sample_timer_, &QTimer::timeout, this, &StreamReceiver::TakeSamples);
  renewal_timer_.setSingleShot(true);
  // Without the uid every answer of the stream makes a new connection.
  connect(&renewal_timer_, &QTimer::timeout, this, [this] { uid_.clear(); });
  silence_.setSingleShot(true);
  connect(&silence_, &QTimer::timeout, this, [this] {
    // A connection can break without an error. A new one is made only once,
    // because older senders keep each closed one in memory until they send.
    if (receiving() && contact_) RenewAfter(kRenewalTime);
    time_.invalidate();
    emit changed();
  });
  silence_.start(kSampleSilence);
  question_timer_.start(kQuestionInterval);
  Ask();
}

bool StreamReceiver::rare() const {
  // The rate of events is 0.
  return description_ && description_->rate < 1;
}

void StreamReceiver::LoseContact() {
  contact_ = false;
  // The samples wait in the old connection until the end of the break.
  renewal_timer_.stop();
  // Without contact the limit of the silence is one second shorter.
  const auto rest = silence_.remainingTimeAsDuration() - kAliveInterval;
  silence_.start(std::max(rest, std::chrono::milliseconds(0)));
}

void StreamReceiver::ReturnContact(std::chrono::milliseconds break_time) {
  contact_ = true;
  // Nobody knows if something was lost, so the time starts from zero.
  if (rare() && receiving()) {
    time_.start();
    seconds_ = 0;
  }
  const std::chrono::milliseconds time =
      std::min<std::chrono::milliseconds>(break_time, kLongestPause) +
      kRenewalTime;
  RenewAfter(time);
  if (receiving()) {
    // The samples came back first, so only the usual limit is longer again.
    silence_.start(silence_.remainingTimeAsDuration() + kAliveInterval);
  } else {
    // The new connection has its own time.
    silence_.start(time + kSampleSilence);
  }
}

void StreamReceiver::Ask() {
  // The stream has one of these ports.
  const QByteArray question = MakeLslQuestion(socket_.localPort());
  for (quint16 port = kFirstLslPort; port <= kLastLslPort; ++port) {
    socket_.writeDatagram(question, address_, port);
  }
}

void StreamReceiver::ReadAnswers() {
  while (socket_.hasPendingDatagrams()) {
    const std::optional<LslAnswer> answer =
        ReadLslAnswer(socket_.receiveDatagram().data());
    if (!answer || !question_timer_.isActive()) continue;
    // Every stream of this computer answers.
    if (answer->uid != id_ && answer->source_id != id_) continue;
    // The connection with this stream can still go on.
    if (inlet_ != nullptr && answer->uid == uid_) continue;
    auto inlet = MakeInlet(answer->description, address_);
    if (inlet == nullptr) continue;
    inlet_ = std::move(inlet);
    uid_ = answer->uid;
    description_.reset();
    time_.invalidate();
    question_timer_.stop();
    renewal_timer_.stop();
    sample_timer_.start(kSampleInterval);
  }
}

void StreamReceiver::TakeSamples() {
  try {
    // Zero seconds, because waiting would stop the window.
    inlet_->open_stream(0);
    if (!description_) description_ = ReadDescription(inlet_->info(0));
    connected_ = true;
  } catch (const lsl::timeout_error&) {
    return;  // Still connecting
  } catch (const lsl::lost_error&) {
    const bool was_receiving = receiving();
    inlet_.reset();
    sample_timer_.stop();
    renewal_timer_.stop();
    question_timer_.start();
    time_.invalidate();
    emit changed();
    if (was_receiving) emit ended();
    return;
  }
  // The samples go nowhere until the first plugin needs them.
  const bool samples = inlet_->flush() > 0;
  if (samples) {
    question_timer_.stop();
    renewal_timer_.stop();
  } else if (!rare()) {
    return;
  }
  silence_.start(contact_ ? kSampleSilence : kSilenceLimit);

  const bool first = !receiving();
  if (first) time_.start();
  const qint64 seconds = time_.elapsed() / 1000;
  if (!first && seconds == seconds_) return;
  seconds_ = seconds;
  emit changed();
}

void StreamReceiver::RenewAfter(std::chrono::milliseconds time) {
  // The stream can be a new one with the same source_id.
  question_timer_.start();
  Ask();
  renewal_timer_.start(time);
}

}  // namespace yggdrasil
