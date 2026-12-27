#ifndef YGGDRASIL_PLUGINS_ACQUISITION_STREAM_RECEIVER_H_
#define YGGDRASIL_PLUGINS_ACQUISITION_STREAM_RECEIVER_H_

#include <lsl_cpp.h>

#include <QByteArray>
#include <QElapsedTimer>
#include <QHostAddress>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QUdpSocket>
#include <chrono>
#include <memory>
#include <optional>

#include "common/stream_data.h"
#include "plugins/acquisition/stream_memory.h"

namespace yggdrasil {

// Finds one LSL stream and receives its samples. When the connection ends, it
// looks for the stream again.
class StreamReceiver : public QObject {
  Q_OBJECT

 public:
  // The stream has this uid or this source_id. The computer with this address
  // sends it.
  StreamReceiver(const QString& id, const QHostAddress& address);

  // False until the first sample comes and after a silence. A rare stream only
  // has to be connected.
  bool receiving() const { return time_.isValid(); }
  // Nothing has come for 6 s, or for 5 s without contact. After a break it has
  // more time.
  bool silent() const { return !silence_.isActive(); }
  // False when the stream could never be reached
  bool connected() const { return connected_; }
  // Events or less than one sample per second, so silence is normal
  bool rare() const;
  // Whole seconds from the first sample to the last one, for a rare stream
  // from the connection until now
  qint64 seconds() const { return seconds_; }
  // Only when receiving and after ready()
  const StreamDescription& description() const { return *description_; }
  // Measured after the last connection, but it is not always possible
  const std::optional<ClockDifference>& clock() const { return clock_; }

  // The samples go there until the end of the connection.
  void set_memory(const std::shared_ptr<StreamMemory>& memory);

  // The computer does not answer.
  void LoseContact();
  // It answers again after a break of this length. The old connection can go on
  // by itself, otherwise a new one is made.
  void ReturnContact(std::chrono::milliseconds break_time);

 signals:
  // It begins, one more second has passed or nothing comes any more
  void changed();
  // There is a new connection. The samples wait until they get a memory.
  void ready();
  // The stream has closed the connection.
  void ended();

 private:
  void Ask();
  void ReadAnswers();
  // Takes everything that LSL has received since the last call.
  void TakeSamples();
  void MeasureClock();
  // Returns false when there were no samples.
  bool ReadSamples();
  // Returns the time of the next one, 0 when there is none. Its values are in
  // sample_ then. Do not trust samples_available(), it also counts a sample
  // that LSL is still writing.
  double ReadSample();
  // Makes a new connection when nothing comes in this time.
  void RenewAfter(std::chrono::milliseconds time);

  const QString id_;
  const QHostAddress address_;
  QUdpSocket socket_;
  // Runs until the stream is found, and after a break until samples come
  QTimer question_timer_;
  // LSL receives the stream in its own thread. Null until the stream is found.
  std::unique_ptr<lsl::stream_inlet> inlet_;
  // Of the found stream
  QString uid_;
  // The old connection has this time to go on
  QTimer renewal_timer_;
  bool contact_ = true;
  bool connected_ = false;
  // Empty until it is read, always before the first sample
  std::optional<StreamDescription> description_;
  // Since the description was read
  QElapsedTimer connection_time_;
  std::optional<ClockDifference> clock_;
  QElapsedTimer clock_time_;
  // Null until the samples can go there
  std::shared_ptr<StreamMemory> memory_;
  // The values of one sample
  QByteArray sample_;
  QTimer sample_timer_;
  QTimer silence_;
  // Valid when receiving
  QElapsedTimer time_;
  qint64 seconds_ = 0;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_ACQUISITION_STREAM_RECEIVER_H_
