#ifndef YGGDRASIL_PLUGINS_ACQUISITION_DATA_SERVER_H_
#define YGGDRASIL_PLUGINS_ACQUISITION_DATA_SERVER_H_

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>
#include <QTcpServer>
#include <QTimer>
#include <memory>

#include "plugins/acquisition/data_connection.h"
#include "plugins/acquisition/source_finder.h"
#include "plugins/acquisition/stream_memory.h"

namespace yggdrasil {

// Other plugins connect here. Each one gets the list of sources whose data is
// received, at once and after every change, and the data that it asks for.
class DataServer : public QObject {
  Q_OBJECT

 public:
  explicit DataServer(SourceFinder* finder, QObject* parent = nullptr);

  quint16 port() const { return server_.serverPort(); }

 private:
  void OnConnection();
  // The plugin has asked for this stream from this sample on.
  void SendStream(DataConnection* plugin, const QString& id, qint64 from);
  void OnSourcesChanged();
  QList<const Source*> UsedSources() const;
  QJsonArray Sources() const;
  void SendToAll(const QJsonObject& message);

  SourceFinder* const finder_;
  QTcpServer server_;
  QList<DataConnection*> plugins_;
  // Also of sources that have ended, because a plugin can still ask for the
  // rest of their data
  QList<std::shared_ptr<StreamMemory>> streams_;
  // The last sent list
  QJsonArray sources_;
  QTimer alive_timer_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_ACQUISITION_DATA_SERVER_H_
