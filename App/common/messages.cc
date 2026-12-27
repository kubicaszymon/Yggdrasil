#include "common/messages.h"

#include <QJsonDocument>

namespace yggdrasil {

QByteArray ToLine(const QJsonObject& message) {
  return QJsonDocument(message).toJson(QJsonDocument::Compact) + '\n';
}

void WriteMessage(QTcpSocket* socket, const QJsonObject& message) {
  if (socket->state() != QTcpSocket::ConnectedState) return;
  socket->write(ToLine(message));
}

QJsonObject ReadMessage(QTcpSocket* socket) {
  return QJsonDocument::fromJson(socket->readLine()).object();
}

}  // namespace yggdrasil
