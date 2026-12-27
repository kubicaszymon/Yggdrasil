#ifndef YGGDRASIL_PLUGINS_ACQUISITION_DATA_CONNECTION_H_
#define YGGDRASIL_PLUGINS_ACQUISITION_DATA_CONNECTION_H_

#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>
#include <QTcpSocket>
#include <memory>

#include "plugins/acquisition/stream_memory.h"

namespace yggdrasil {

// Connection with one plugin. It gets the data as fast as it reads, the rest
// waits in the memory of the streams.
class DataConnection : public QObject {
  Q_OBJECT

 public:
  // Takes the socket over.
  DataConnection(QTcpSocket* socket, QObject* parent);

  void Send(const QJsonObject& message);
  void Flush() { socket_->flush(); }
  // From now on the plugin gets the data of this stream. It needs the samples
  // from this number on.
  void SendStream(const std::shared_ptr<StreamMemory>& memory, qint64 from);

 signals:
  // The plugin asks for a stream.
  void asked(const QString& stream, qint64 from);
  void closed();

 private:
  struct Stream {
    std::shared_ptr<StreamMemory> memory;
    // Of the next message for this plugin
    qint64 place;
  };

  void ReadMessages();
  void SendData();

  QTcpSocket* const socket_;
  QList<Stream> streams_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_ACQUISITION_DATA_CONNECTION_H_
