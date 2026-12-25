#include "plugins/acquisition/agent_connection.h"

#include <QStringList>

#include "common/messages.h"

namespace yggdrasil {

AgentConnection::AgentConnection(QObject* parent) : QObject(parent) {
  // Messages are short, so a longer one cannot fill the memory.
  socket_.setReadBufferSize(65536);
  connect(&socket_, &QTcpSocket::readyRead, this,
          &AgentConnection::ReadMessages);
  connect(&socket_, &QTcpSocket::stateChanged, this,
          &AgentConnection::OnStateChanged);

  connect(&alive_timer_, &QTimer::timeout, this,
          [this] { WriteMessage(&socket_, {{"type", "alive"}}); });
  // A broken Wi-Fi gives no error, only silence.
  silence_.setSingleShot(true);
  connect(&silence_, &QTimer::timeout, &socket_, &QTcpSocket::abort);
}

AgentConnection::~AgentConnection() {
  // The socket closes with this object and must not call it any more.
  socket_.disconnect(this);
}

void AgentConnection::Open(const QHostAddress& address, quint16 port) {
  silence_.start(kSilenceLimit);
  alive_timer_.start(kAliveInterval);
  socket_.connectToHost(address, port);
}

void AgentConnection::ReadMessages() {
  while (socket_.canReadLine()) {
    const QJsonObject message = ReadMessage(&socket_);
    silence_.start();
    const QString type = message["type"].toString();
    if (type == "devices") {
      UpdateSources(message["devices"].toArray());
    } else if (type == "refused") {
      Source* source = sources_.value(message["device"].toString());
      if (source != nullptr) source->Refuse(message["reason"].toString());
    }
  }
}

void AgentConnection::OnStateChanged(QAbstractSocket::SocketState state) {
  if (state != QAbstractSocket::UnconnectedState) return;
  UpdateSources({});
  emit closed();
}

void AgentConnection::UpdateSources(const QJsonArray& devices) {
  QStringList gone = sources_.keys();
  for (const QJsonValue& value : devices) {
    const QJsonObject device = value.toObject();
    const QString id = device["id"].toString();
    gone.removeOne(id);
    if (Source* known = sources_.value(id)) {
      known->Update(device);
      continue;
    }
    // Inside one computer both sides have the same address.
    const bool here = socket_.peerAddress() == socket_.localAddress();
    auto* source = new Source(
        device,
        here ? QHostAddress(QHostAddress::LocalHost) : socket_.peerAddress(),
        this);
    connect(source, &Source::startRequested, this,
            [this, id](const QJsonObject& values) {
              WriteMessage(
                  &socket_,
                  {{"type", "start"}, {"device", id}, {"values", values}});
            });
    connect(source, &Source::stopRequested, this, [this, id] {
      WriteMessage(&socket_, {{"type", "stop"}, {"device", id}});
    });
    sources_.insert(id, source);
    emit added(source);
  }
  for (const QString& id : gone) {
    Source* source = sources_.take(id);
    emit removed(source);
    source->deleteLater();
  }
}

}  // namespace yggdrasil
