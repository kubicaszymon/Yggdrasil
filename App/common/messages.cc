#include "common/messages.h"

#include <QJsonDocument>

namespace yggdrasil {

void WriteMessage(QTcpSocket* socket, const QJsonObject& message) {
  if (socket->state() != QTcpSocket::ConnectedState) return;
  socket->write(QJsonDocument(message).toJson(QJsonDocument::Compact) + '\n');
}

QJsonObject ReadMessage(QTcpSocket* socket) {
  return QJsonDocument::fromJson(socket->readLine()).object();
}

}  // namespace yggdrasil
