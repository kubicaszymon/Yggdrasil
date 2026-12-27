#ifndef YGGDRASIL_PLUGINS_ACQUISITION_STREAM_MEMORY_H_
#define YGGDRASIL_PLUGINS_ACQUISITION_STREAM_MEMORY_H_

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>
#include <chrono>
#include <limits>
#include <optional>

#include "common/stream_data.h"

namespace yggdrasil {

// The data of one stream as messages for other plugins (common/messages.h). The
// last minute stays here, so a plugin that hung or crashed can still get it.
class StreamMemory : public QObject {
  Q_OBJECT

 public:
  explicit StreamMemory(const StreamDescription& description);

  // Every stream has another one, because its samples are counted from zero.
  const QString& id() const { return id_; }
  const StreamDescription& description() const { return description_; }
  bool ended() const { return ended_; }
  // It has ended, and longer ago than the memory reaches.
  bool expired() const;

  // The same source has connected again.
  void Continue(const std::optional<ClockDifference>& clock);
  void AddClock(const ClockDifference& clock);
  // The time comes from the clock of the source. The message is ready after
  // Flush().
  void AddSample(double time, const QByteArray& values);
  void Flush();
  // The source goes on with the next stream, or with none when it is empty.
  void End(const QString& next);

  // The place of the first message that a plugin needs when it already has all
  // samples before this one
  qint64 Find(qint64 sample) const;
  // Returns the message and moves the place to the next one. Empty when there
  // is no new one yet.
  QByteArray Read(qint64* place) const;

 signals:
  // There is a new message.
  void added();

 private:
  struct Message {
    std::chrono::steady_clock::time_point time;
    // The number of its first sample, or of the next one when it has none
    qint64 first;
    qint64 count;
    bool clock;
    QByteArray data;
  };

  // The bytes go right after the line of the message.
  void Add(QJsonObject message, qint64 count = 0, const QByteArray& bytes = {});

  const QString id_;
  const StreamDescription description_;
  bool ended_ = false;
  // The samples since the last Flush()
  QByteArray times_;
  QByteArray values_;
  // How many samples are in all messages until now
  qint64 count_ = 0;
  // Of the last sample. It is not a number before the first one, so there is no
  // gap before it.
  double last_time_ = std::numeric_limits<double>::quiet_NaN();
  // The last one of this connection, empty when it could not be measured
  std::optional<ClockDifference> clock_;
  QList<Message> messages_;
  // How many old messages were removed, so also the place of the first one here
  qint64 removed_ = 0;
  // The last removed message about the clock, the oldest samples need it.
  QByteArray removed_clock_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_ACQUISITION_STREAM_MEMORY_H_
