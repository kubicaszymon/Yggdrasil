#include "core/plugin_server.h"

#include <QHostAddress>

#include "common/messages.h"
#include "core/plugin.h"

namespace yggdrasil {

PluginServer::PluginServer(quint16 port, PluginList* plugins, QObject* parent)
    : QObject(parent), plugins_(plugins) {
  connect(&server_, &QTcpServer::newConnection, this,
          &PluginServer::OnConnection);
  // LocalHost: only programs on this computer can connect.
  if (!server_.listen(QHostAddress::LocalHost, port)) {
    error_ = QString("Port %1 is not free").arg(port);
  }
}

bool PluginServer::ShowOther(quint16 port) {
  QTcpSocket socket;
  socket.connectToHost(QHostAddress::LocalHost, port);
  if (!socket.waitForConnected(1000)) return false;
  WriteMessage(&socket, {{"type", "show"}});
  // It answers a bit later when it is just starting.
  while (!socket.canReadLine()) {
    if (!socket.waitForReadyRead(5000)) return false;
  }
  return ReadMessage(&socket)["type"].toString() == "shown";
}

void PluginServer::OnConnection() {
  while (QTcpSocket* socket = server_.nextPendingConnection()) {
    // Our messages are short, so a longer one cannot fill the memory.
    socket->setReadBufferSize(65536);
    connect(socket, &QTcpSocket::readyRead, this,
            [this, socket] { ReadFirstMessage(socket); });
    connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
  }
}

void PluginServer::ReadFirstMessage(QTcpSocket* socket) {
  if (!socket->canReadLine()) return;
  const QJsonObject message = ReadMessage(socket);
  const QString type = message["type"].toString();
  if (type == "register") {
    Register(socket, message);
  } else if (type == "show") {
    WriteMessage(socket, {{"type", "shown"}});
    emit showRequested();
  } else {
    socket->disconnectFromHost();
  }
}

void PluginServer::Register(QTcpSocket* socket, const QJsonObject& message) {
  Plugin* plugin = plugins_->Find(message["id"].toString());
  if (plugin != nullptr && !plugin->connected()) {
    // From now on the plugin reads its messages.
    socket->disconnect(this);
    plugin->SetConnection(socket, message["processId"].toInteger(),
                          !message["startedByCore"].toBool());
    return;
  }
  const char* reason = plugin == nullptr ? "unknown id" : "it runs already";
  WriteMessage(socket, {{"type", "refused"}, {"reason", reason}});
  socket->disconnectFromHost();
}

}  // namespace yggdrasil
