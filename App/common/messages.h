#ifndef YGGDRASIL_COMMON_MESSAGES_H_
#define YGGDRASIL_COMMON_MESSAGES_H_

#include <QByteArray>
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
// - from a plugin: "register" (with "id", "processId", "startedByCore" and
//   "port", which is 0 when other plugins cannot connect to it), "alive",
//   "closing", "where is" (with "plugin", the id of another one)
// - from the core: "shut down", "refused" (with "reason"), "port" (an answer to
//   "where is", with "plugin" and "port", which is 0 when it does not run)
// - from a second Yggdrasil: "show", the first one answers "shown"
// - from an agent: "devices" (what it has, what it does and what can be set, to
//   everybody after every change), "refused" (an answer to "start", with
//   "device" and "reason"), "alive"
// - to an agent: "start" (with "device" and "values"), "stop" (with "device"),
//   "alive"
// - from Acquisition to other plugins: "sources" (everything whose data it
//   receives, after every change, each with "name", "type", "lost" and
//   "stream", the id of its data, which is empty before the first data),
//   "stream" (an answer to "receive", with "stream" and "description"), then
//   the data of this stream (see below), "alive", "closing"
// - to Acquisition: "receive" (with "stream" and "from", the number of the
//   first wanted sample)
// Only the search for agents uses UDP, one JSON in a packet: "who is there"
// (with "version") and the answer "here" (with "version", "name" and "agent",
// an id that never changes).
//
// The data of a stream are these messages, each with "stream". Their fields are
// explained in common/stream_data.h.
// - "clock" (with "time", "difference" and "uncertainty"), before the samples
//   of every new connection with the source and then about every 5 s
// - "samples" (with "first", "count" and "bytes"). Right after the line come so
//   many bytes: the time of every sample as a double and then the values.
// - "gap" (with "from", "to" and "missing"). These samples have no numbers, so
//   a jump in the numbers always means that the plugin was too slow.
// - "ended" (with "next"), the last one. When the source has other settings
//   now, "next" is the stream with which it goes on, otherwise it is empty.

// The message as it goes to the socket
QByteArray ToLine(const QJsonObject& message);
void WriteMessage(QTcpSocket* socket, const QJsonObject& message);

// Call it only when canReadLine() is true. The message is empty when the line
// is not valid.
QJsonObject ReadMessage(QTcpSocket* socket);

}  // namespace yggdrasil

#endif  // YGGDRASIL_COMMON_MESSAGES_H_
