#ifndef YGGDRASIL_PLUGINS_ACQUISITION_STREAM_RECEIVER_H_
#define YGGDRASIL_PLUGINS_ACQUISITION_STREAM_RECEIVER_H_

#include <lsl_cpp.h>

#include <QElapsedTimer>
#include <QHostAddress>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QUdpSocket>
#include <memory>
#include <optional>

namespace yggdrasil {

// Finds one LSL stream and receives its samples. When the stream ends, it
// looks for it again.
class StreamReceiver : public QObject {
  Q_OBJECT

 public:
  // The stream has this uid or this source_id. The computer with this address
  // sends it.
  StreamReceiver(const QString& id, const QHostAddress& address);

  // False until the first sample comes. Events are rare, so a stream of them
  // only has to be connected.
  bool receiving() const { return time_.isValid(); }
  // Whole seconds from the first sample to the last one, for events from the
  // connection until now
  qint64 seconds() const { return seconds_; }
  // Empty when the stream does not tell them
  QStringList channel_names() const { return channel_names_; }

 signals:
  // It begins, one more second has passed or the stream has ended
  void changed();

 private:
  void Ask();
  void ReadAnswers();
  // Takes everything that LSL has received since the last call.
  void TakeSamples();

  const QString id_;
  const QHostAddress address_;
  QUdpSocket socket_;
  // Runs until the stream is found
  QTimer question_timer_;
  // LSL receives the stream in its own thread. Null until the stream is found.
  std::unique_ptr<lsl::stream_inlet> inlet_;
  // Empty until the full description is read
  std::optional<lsl::stream_info> description_;
  QStringList channel_names_;
  QTimer sample_timer_;
  // Valid when receiving
  QElapsedTimer time_;
  qint64 seconds_ = 0;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_ACQUISITION_STREAM_RECEIVER_H_
