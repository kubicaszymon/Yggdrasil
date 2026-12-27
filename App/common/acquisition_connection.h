#ifndef YGGDRASIL_COMMON_ACQUISITION_CONNECTION_H_
#define YGGDRASIL_COMMON_ACQUISITION_CONNECTION_H_

#include <QByteArray>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>
#include <QTcpSocket>
#include <QTimer>

#include "common/core_connection.h"
#include "common/stream_data.h"

namespace yggdrasil {

// Something whose data Acquisition receives, e.g. an EEG amplifier
struct DataSource {
  QString name;
  // For example "EEG"
  QString type;
  // The data should come, but it does not.
  bool lost = false;
  // The id of its data, empty before the first data. It is another one when the
  // source comes back with other settings.
  QString stream;
};

bool operator==(const DataSource& a, const DataSource& b);

// Connects a plugin with Acquisition and receives the data of all its sources.
// The order of starting them does not matter, and after a break it connects
// again by itself and gets what it has missed.
class AcquisitionConnection : public QObject {
  Q_OBJECT

 public:
  explicit AcquisitionConnection(CoreConnection* core,
                                 QObject* parent = nullptr);
  ~AcquisitionConnection() override;

  // Acquisition answers.
  bool connected() const { return connected_; }
  // Without contact these are the last known sources, all of them lost.
  const QList<DataSource>& sources() const { return sources_; }

 signals:
  // The connection or the sources are different.
  void changed();
  // The first signal of every stream, the others come between it and
  // streamEnded().
  void streamStarted(const QString& stream,
                     const StreamDescription& description);
  void clockMeasured(const QString& stream, const ClockDifference& clock);
  void gapFound(const QString& stream, const Gap& gap);
  void samplesReceived(const QString& stream, const Samples& samples);
  // This plugin was too slow, so it has lost samples that Acquisition had.
  void samplesMissed(const QString& stream, qint64 count);
  // When the source has other settings now, it goes on with the next stream.
  void streamEnded(const QString& stream, const QString& next);

 private:
  struct Stream {
    // Its description has come.
    bool started = false;
    // The number of the next sample, not known before the first ones
    qint64 next_sample = -1;
  };

  void ReadMessages();
  void OnMessage(const QJsonObject& message, const QByteArray& bytes);
  void OnSamples(const QString& id, const QJsonObject& message,
                 const QByteArray& bytes);
  void AskForStream(const QString& id);
  void EndStream(const QString& id, const QString& next);
  void LoseContact();
  void SetState(bool connected, const QList<DataSource>& sources);

  CoreConnection* const core_;
  QTcpSocket socket_;
  // Asks the core where Acquisition is, as long as there is no connection.
  QTimer question_timer_;
  // Acquisition hangs when it runs out.
  QTimer silence_;
  bool connected_ = false;
  QList<DataSource> sources_;
  // Everything that has not ended yet
  QHash<QString, Stream> streams_;
  // The last message, when its bytes have not come yet
  QJsonObject message_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_COMMON_ACQUISITION_CONNECTION_H_
