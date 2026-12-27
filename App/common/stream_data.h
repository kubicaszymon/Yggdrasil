#ifndef YGGDRASIL_COMMON_STREAM_DATA_H_
#define YGGDRASIL_COMMON_STREAM_DATA_H_

#include <QByteArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QList>
#include <QString>
#include <QStringList>

namespace yggdrasil {

// What a stream says about its data
struct StreamDescription {
  // Samples per second, 0 when they come at uneven times
  double rate = 0;
  int channel_count = 0;
  // Of every value, in the words of LSL: "float32", "double64", "int8",
  // "int16", "int32", "int64" or "string"
  QString format;
  // One text for every channel, but some streams do not tell them
  QStringList names;
  QStringList units;
  QStringList types;
  // Everything above and more, as it came from LSL. A file with the data needs
  // it.
  QString xml;
};

// Two starts of the same stream are equal, although each has its own id in the
// XML.
bool operator==(const StreamDescription& a, const StreamDescription& b);

QJsonObject ToJson(const StreamDescription& stream);
StreamDescription ReadStreamDescription(const QJsonValue& json);

// One measurement of the clock of a source, in seconds
struct ClockDifference {
  // This is what it showed.
  double time = 0;
  // The clock of this computer showed so much more.
  double difference = 0;
  // The largest error
  double uncertainty = 0;
};

// A break in the data of a source
struct Gap {
  // The times of the last sample before it and of the first one after it, on
  // the clock that the source has after it
  double from = 0;
  double to = 0;
  // How many samples were lost
  double missing = 0;
};

struct Samples {
  // The number of the first one, counted from the start of the stream
  qint64 first = 0;
  // One for every sample, on the clock of the source
  QList<double> times;
  // All values of the first sample, then all of the second one and so on, in
  // the format of the stream. Before every text stands its length in 4 bytes.
  QByteArray values;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_COMMON_STREAM_DATA_H_
