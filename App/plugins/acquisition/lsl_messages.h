#ifndef YGGDRASIL_PLUGINS_ACQUISITION_LSL_MESSAGES_H_
#define YGGDRASIL_PLUGINS_ACQUISITION_LSL_MESSAGES_H_

#include <QByteArray>
#include <QString>
#include <optional>

namespace yggdrasil {

// Every LSL stream answers a question over UDP. The format comes from
// docs/internals/discovery.md in liblsl.

// All streams of one computer listen here, but only a question for everybody
// reaches each of them.
constexpr quint16 kLslPort = 16571;
// Each stream also has a port of its own, the first free one of these.
constexpr quint16 kFirstLslPort = 16572;
constexpr quint16 kLastLslPort = 16603;

// The answers come to the given port.
QByteArray MakeLslQuestion(quint16 answer_port);

// What a stream says about itself
struct LslAnswer {
  // Another one after every start of the stream
  QString uid;
  QString name;
  QString type;
  // The same after every start, but some streams have none
  QString source_id;
  // The name of its computer
  QString hostname;
  // Samples per second, 0 when they come at uneven times
  double rate = 0;
  int channel_count = 0;
  // The port of its own
  quint16 port = 0;
  // Everything above and more as XML, LSL needs it to receive the stream
  QString description;
};

// Empty when the packet is not a valid answer.
std::optional<LslAnswer> ReadLslAnswer(const QByteArray& packet);
// The same for the description alone
std::optional<LslAnswer> ReadLslDescription(const QString& description);

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_ACQUISITION_LSL_MESSAGES_H_
