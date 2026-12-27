#ifndef YGGDRASIL_PLUGINS_VIEWER_STREAM_TEXT_H_
#define YGGDRASIL_PLUGINS_VIEWER_STREAM_TEXT_H_

#include <QHash>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QtQmlIntegration>
#include <optional>

#include "common/acquisition_connection.h"
#include "common/stream_data.h"

namespace yggdrasil {

// Says in words what comes from Acquisition. Only until there is a plot.
class StreamText : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("main() creates the text")
  Q_PROPERTY(QString text READ text NOTIFY changed)

 public:
  explicit StreamText(const AcquisitionConnection* acquisition,
                      QObject* parent = nullptr);

  QString text() const;

 signals:
  void changed();

 private:
  struct Stream {
    StreamDescription description;
    qint64 received = 0;
    // The number of the last sample
    qint64 last = 0;
    // Samples that this plugin has lost
    qint64 missed = 0;
    int gaps = 0;
    // Samples that the source has lost
    double missing = 0;
    std::optional<ClockDifference> clock;
  };

  const AcquisitionConnection* const acquisition_;
  QHash<QString, Stream> streams_;
  QTimer timer_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_VIEWER_STREAM_TEXT_H_
