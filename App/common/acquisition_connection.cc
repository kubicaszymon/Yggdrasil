#include "common/acquisition_connection.h"

#include <QHostAddress>
#include <QJsonArray>
#include <algorithm>
#include <chrono>
#include <cstring>
#include <tuple>
#include <utility>

#include "common/messages.h"

namespace yggdrasil {
namespace {

constexpr char kAcquisition[] = "acquisition";
constexpr std::chrono::seconds kQuestionInterval(1);

QList<DataSource> ReadSources(const QJsonArray& list) {
  QList<DataSource> sources;
  for (const QJsonValue& source : list) {
    sources.append({source["name"].toString(), source["type"].toString(),
                    source["lost"].toBool(), source["stream"].toString()});
  }
  return sources;
}

}  // namespace

bool operator==(const DataSource& a, const DataSource& b) {
  return std::tie(a.name, a.type, a.lost, a.stream) ==
         std::tie(b.name, b.type, b.lost, b.stream);
}

AcquisitionConnection::AcquisitionConnection(CoreConnection* core,
                                             QObject* parent)
    : QObject(parent), core_(core) {
  connect(&question_timer_, &QTimer::timeout, this,
          [this] { core_->FindPlugin(kAcquisition); });
  question_timer_.start(kQuestionInterval);
  connect(core_, &CoreConnection::pluginFound, this,
          [this](const QString& id, quint16 port) {
            if (id != kAcquisition) return;
            if (socket_.state() != QTcpSocket::UnconnectedState) return;
            socket_.connectToHost(QHostAddress::LocalHost, port);
          });

  connect(&socket_, &QTcpSocket::connected, this, [this] {
    question_timer_.stop();
    silence_.start(kSilenceLimit);
    // The data goes on from where it has stopped.
    for (const QString& stream : streams_.keys()) AskForStream(stream);
  });
  connect(&socket_, &QTcpSocket::readyRead, this,
          &AcquisitionConnection::ReadMessages);
  connect(&socket_, &QTcpSocket::disconnected, this,
          &AcquisitionConnection::LoseContact);
  silence_.setSingleShot(true);
  connect(&silence_, &QTimer::timeout, &socket_, &QTcpSocket::abort);
}

AcquisitionConnection::~AcquisitionConnection() {
  // Otherwise the end of the socket would still call LoseContact().
  socket_.disconnect(this);
}

void AcquisitionConnection::ReadMessages() {
  silence_.start();
  while (!message_.isEmpty() || socket_.canReadLine()) {
    if (message_.isEmpty()) message_ = ReadMessage(&socket_);
    const qint64 size = message_["bytes"].toInteger();
    if (socket_.bytesAvailable() < size) return;
    OnMessage(std::exchange(message_, {}), socket_.read(size));
  }
}

void AcquisitionConnection::OnMessage(const QJsonObject& message,
                                      const QByteArray& bytes) {
  const QString type = message["type"].toString();
  if (type == "sources") {
    SetState(true, ReadSources(message["sources"].toArray()));
    for (const DataSource& source : sources_) {
      if (source.stream.isEmpty() || streams_.contains(source.stream)) continue;
      streams_.insert(source.stream, {});
      AskForStream(source.stream);
    }
    return;
  }
  if (type == "closing") {
    // The user has ended it, so nothing is lost.
    for (const QString& stream : streams_.keys()) EndStream(stream, "");
    SetState(false, {});
    return;
  }
  const QString id = message["stream"].toString();
  if (type == "stream") {
    // After a break it comes again.
    if (std::exchange(streams_[id].started, true)) return;
    emit streamStarted(id, ReadStreamDescription(message["description"]));
  } else if (type == "clock") {
    emit clockMeasured(
        id, {message["time"].toDouble(), message["difference"].toDouble(),
             message["uncertainty"].toDouble()});
  } else if (type == "gap") {
    emit gapFound(id, {message["from"].toDouble(), message["to"].toDouble(),
                       message["missing"].toDouble()});
  } else if (type == "samples") {
    OnSamples(id, message, bytes);
  } else if (type == "ended") {
    EndStream(id, message["next"].toString());
  }
}

void AcquisitionConnection::OnSamples(const QString& id,
                                      const QJsonObject& message,
                                      const QByteArray& bytes) {
  Samples samples;
  samples.first = message["first"].toInteger();
  samples.times.resize(message["count"].toInteger());
  const qsizetype size = samples.times.size() * sizeof(double);
  std::memcpy(samples.times.data(), bytes.data(), size);
  samples.values = bytes.sliced(size);

  qint64& next = streams_[id].next_sample;
  const qint64 missed = next < 0 ? 0 : samples.first - next;
  next = samples.first + samples.times.size();
  if (missed > 0) emit samplesMissed(id, missed);
  emit samplesReceived(id, samples);
}

void AcquisitionConnection::AskForStream(const QString& id) {
  // Zero means everything that Acquisition still has.
  const qint64 next = std::max<qint64>(0, streams_[id].next_sample);
  WriteMessage(&socket_, {{"type", "receive"}, {"stream", id}, {"from", next}});
}

void AcquisitionConnection::EndStream(const QString& id, const QString& next) {
  // It can end before its description comes.
  if (streams_.take(id).started) emit streamEnded(id, next);
}

void AcquisitionConnection::LoseContact() {
  message_ = {};
  silence_.stop();
  question_timer_.start();
  QList<DataSource> sources = sources_;
  for (DataSource& source : sources) source.lost = true;
  SetState(false, sources);
}

void AcquisitionConnection::SetState(bool connected,
                                     const QList<DataSource>& sources) {
  if (connected == connected_ && sources == sources_) return;
  connected_ = connected;
  sources_ = sources;
  emit changed();
}

}  // namespace yggdrasil
