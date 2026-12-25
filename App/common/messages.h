#ifndef YGGDRASIL_COMMON_MESSAGES_H_
#define YGGDRASIL_COMMON_MESSAGES_H_

#include <QJsonObject>
#include <QTcpSocket>
#include <chrono>

namespace yggdrasil {

// The core listens on this port when settings do not say otherwise.
constexpr quint16 kDefaultPort = 45700;

// An agent is the program next to a device. It listens on the first free of
// these ports, the same number for UDP and TCP.
constexpr quint16 kFirstAgentPort = 45701;
constexpr quint16 kLastAgentPort = 45710;
// Agents are updated separately, so they say which messages they know.
constexpr int kAgentVersion = 1;

// Plugins and agents send "alive" this often.
constexpr std::chrono::seconds kAliveInterval(1);
// Silence for this time means that the other side does not respond.
constexpr std::chrono::seconds kSilenceLimit(5);

// One message is one line of JSON. The field "type" says what it is:
// - from a plugin: "register" (with "id", "processId" and "startedByCore"),
//   "alive", "closing"
// - from the core: "shut down", "refused" (with "reason")
// - from a second Yggdrasil: "show", the first one answers "shown"
// - from an agent: "devices" (what it has, what it does and what can be set, to
//   everybody after every change), "refused" (an answer to "start", with
//   "device" and "reason"), "alive"
// - to an agent: "start" (with "device" and "values"), "stop" (with "device"),
//   "alive"
// Only the search for agents uses UDP, one JSON in a packet: "who is there"
// (with "version") and the answer "here" (with "version", "name" and "agent",
// an id that never changes).
void WriteMessage(QTcpSocket* socket, const QJsonObject& message);

// Call it only when canReadLine() is true. The message is empty when the line
// is not valid.
QJsonObject ReadMessage(QTcpSocket* socket);

}  // namespace yggdrasil

#endif  // YGGDRASIL_COMMON_MESSAGES_H_
