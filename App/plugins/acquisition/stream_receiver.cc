#include "plugins/acquisition/stream_receiver.h"

#include <QNetworkDatagram>
#include <QRegularExpression>
#include <algorithm>
#include <chrono>
#include <optional>

#include "plugins/acquisition/lsl_messages.h"

namespace yggdrasil {
namespace {

constexpr std::chrono::seconds kQuestionInterval(1);

// About 50 times per second
constexpr std::chrono::milliseconds kSampleInterval(20);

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

QStringList ChannelNames(lsl::stream_info description) {
  QStringList names;
  lsl::xml_element channel =
      description.desc().child("channels").child("channel");
  for (; !channel.empty(); channel = channel.next_sibling("channel")) {
    const QString name = QString::fromUtf8(channel.child_value("label"));
    if (!name.isEmpty()) names.append(name);
  }
  return names;
}

}  // namespace

StreamReceiver::StreamReceiver(const QString& id, const QHostAddress& address)
    : id_(id), address_(address) {
  connect(&socket_, &QUdpSocket::readyRead, this, &StreamReceiver::ReadAnswers);
  socket_.bind(QHostAddress::AnyIPv4);
  connect(&question_timer_, &QTimer::timeout, this, &StreamReceiver::Ask);
  connect(&sample_timer_, &QTimer::timeout, this, &StreamReceiver::TakeSamples);
  question_timer_.start(kQuestionInterval);
  Ask();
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
    if (!answer || inlet_ != nullptr) continue;
    // Every stream of this computer answers.
    if (answer->uid != id_ && answer->source_id != id_) continue;
    inlet_ = MakeInlet(answer->description, address_);
    if (inlet_ == nullptr) continue;
    question_timer_.stop();
    sample_timer_.start(kSampleInterval);
  }
}

void StreamReceiver::TakeSamples() {
  try {
    // Zero seconds, because waiting would stop the window.
    inlet_->open_stream(0);
    if (!description_) {
      description_ = inlet_->info(0);
      channel_names_ = ChannelNames(*description_);
    }
  } catch (const lsl::timeout_error&) {
    return;  // Still connecting
  } catch (const lsl::lost_error&) {
    inlet_.reset();
    description_.reset();
    channel_names_.clear();
    sample_timer_.stop();
    question_timer_.start();
    time_.invalidate();
    seconds_ = 0;
    emit changed();
    return;
  }
  // The samples go nowhere until the first plugin needs them.
  const bool silent = inlet_->flush() == 0;
  // Events come rarely.
  const bool events = description_->nominal_srate() == lsl::IRREGULAR_RATE;
  if (silent && !events) return;

  const bool first = !receiving();
  if (first) time_.start();
  const qint64 seconds = time_.elapsed() / 1000;
  if (!first && seconds == seconds_) return;
  seconds_ = seconds;
  emit changed();
}

}  // namespace yggdrasil
