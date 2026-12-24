#include "plugins/acquisition/lsl_stream.h"

#include <QJsonObject>
#include <QNetworkDatagram>
#include <QNetworkInterface>
#include <optional>

#include "common/messages.h"

namespace yggdrasil {

LslStream::LslStream(const LslAnswer& stream, const QHostAddress& address,
                     QObject* parent)
    : QObject(parent), uid_(stream.uid) {
  const bool here = QNetworkInterface::allAddresses().contains(address);
  // A stream is described in the same way as a device of an agent.
  source_ = new Source(QJsonObject{{"name", stream.name},
                                   {"type", stream.type},
                                   {"kind", "LSL stream"},
                                   {"state", "ready"}},
                       here ? "this computer" : address.toString(), this);

  connect(&socket_, &QUdpSocket::readyRead, this, &LslStream::ReadAnswers);
  socket_.bind(QHostAddress::AnyIPv4);
  // This address works also when the network is switched off.
  const QHostAddress target =
      here ? QHostAddress(QHostAddress::LocalHost) : address;
  connect(&alive_timer_, &QTimer::timeout, this,
          [this, target, port = stream.port] {
            socket_.writeDatagram(MakeLslQuestion(socket_.localPort()), target,
                                  port);
          });
  alive_timer_.start(kAliveInterval);
  silence_.setSingleShot(true);
  connect(&silence_, &QTimer::timeout, this, &LslStream::closed);
  silence_.start(kSilenceLimit);
}

void LslStream::ReadAnswers() {
  while (socket_.hasPendingDatagrams()) {
    const std::optional<LslAnswer> answer =
        ReadLslAnswer(socket_.receiveDatagram().data());
    // Another stream can have the same port later.
    if (answer && answer->uid == uid_) silence_.start();
  }
}

}  // namespace yggdrasil
