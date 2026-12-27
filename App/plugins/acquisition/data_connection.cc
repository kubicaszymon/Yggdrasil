#include "plugins/acquisition/data_connection.h"

#include <QByteArray>

#include "common/messages.h"
#include "common/stream_data.h"

namespace yggdrasil {
namespace {

// How many bytes can wait in the socket. Without a limit a plugin that hangs
// would fill the whole RAM.
constexpr qint64 kLongestQueue = 1024 * 1024;

}  // namespace

DataConnection::DataConnection(QTcpSocket* socket, QObject* parent)
    : QObject(parent), socket_(socket) {
  socket_->setParent(this);
  // Small messages go at once and do not wait for the next ones.
  socket_->setSocketOption(QAbstractSocket::LowDelayOption, 1);
  connect(socket_, &QTcpSocket::readyRead, this, &DataConnection::ReadMessages);
  connect(socket_, &QTcpSocket::bytesWritten, this, &DataConnection::SendData);
  connect(socket_, &QTcpSocket::disconnected, this, &DataConnection::closed);
}

void DataConnection::Send(const QJsonObject& message) {
  WriteMessage(socket_, message);
}

void DataConnection::SendStream(const std::shared_ptr<StreamMemory>& memory,
                                qint64 from) {
  Send({{"type", "stream"},
        {"stream", memory->id()},
        {"description", ToJson(memory->description())}});
  streams_.append({memory, memory->Find(from)});
  connect(memory.get(), &StreamMemory::added, this, &DataConnection::SendData);
  SendData();
}

void DataConnection::ReadMessages() {
  while (socket_->canReadLine()) {
    const QJsonObject message = ReadMessage(socket_);
    if (message["type"] == "receive") {
      emit asked(message["stream"].toString(), message["from"].toInteger());
    }
  }
}

void DataConnection::SendData() {
  // Every stream has its turn, so the others do not wait for a long one.
  qsizetype checked = 0;
  while (checked < streams_.size() && socket_->bytesToWrite() < kLongestQueue) {
    Stream stream = streams_.takeFirst();
    const QByteArray message = stream.memory->Read(&stream.place);
    if (!message.isEmpty()) {
      socket_->write(message);
      checked = 0;
    } else if (stream.memory->ended()) {
      continue;  // The plugin has everything.
    } else {
      ++checked;
    }
    streams_.append(stream);
  }
}

}  // namespace yggdrasil
