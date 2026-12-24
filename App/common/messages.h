#ifndef YGGDRASIL_COMMON_MESSAGES_H_
#define YGGDRASIL_COMMON_MESSAGES_H_

#include <QJsonObject>
#include <QTcpSocket>
#include <chrono>

namespace yggdrasil {

// The core listens on this port when settings do not say otherwise.
constexpr quint16 kDefaultPort = 45700;

// A plugin sends "alive" this often.
constexpr std::chrono::seconds kAliveInterval(1);
// A plugin that is silent for this time is shown as not responding.
constexpr std::chrono::seconds kSilenceLimit(5);

// One message is one line of JSON. The field "type" says what it is:
// - from a plugin: "register" (with "id", "processId" and "startedByCore"),
//   "alive", "closing"
// - from the core: "shut down", "refused" (with "reason")
// - from a second Yggdrasil: "show", the first one answers "shown"
void WriteMessage(QTcpSocket* socket, const QJsonObject& message);

// Call it only when canReadLine() is true. The message is empty when the line
// is not valid.
QJsonObject ReadMessage(QTcpSocket* socket);

}  // namespace yggdrasil

#endif  // YGGDRASIL_COMMON_MESSAGES_H_
