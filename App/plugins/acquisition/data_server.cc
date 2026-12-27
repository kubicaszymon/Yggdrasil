#include "plugins/acquisition/data_server.h"

#include <QCoreApplication>
#include <QHostAddress>
#include <QTcpSocket>

#include "common/messages.h"

namespace yggdrasil {

DataServer::DataServer(SourceFinder* finder, QObject* parent)
    : QObject(parent), finder_(finder), sources_(Sources()) {
  connect(&server_, &QTcpServer::newConnection, this,
          &DataServer::OnConnection);
  // Any free port, the core tells it to the others. LocalHost: only programs on
  // this computer can connect.
  if (!server_.listen(QHostAddress::LocalHost)) {
    qCritical("Other plugins cannot connect: %s",
              qUtf8Printable(server_.errorString()));
  }
  connect(finder_, &SourceFinder::changed, this, &DataServer::OnSourcesChanged);
  connect(&alive_timer_, &QTimer::timeout, this, [this] {
    SendToAll({{"type", "alive"}});
    streams_.removeIf([](const auto& stream) { return stream->expired(); });
  });
  alive_timer_.start(kAliveInterval);
  // Without this message the sources would look lost.
  connect(qApp, &QCoreApplication::aboutToQuit, this, [this] {
    SendToAll({{"type", "closing"}});
    for (DataConnection* plugin : plugins_) plugin->Flush();
  });
}

void DataServer::OnConnection() {
  while (QTcpSocket* socket = server_.nextPendingConnection()) {
    auto* plugin = new DataConnection(socket, this);
    plugins_.append(plugin);
    connect(plugin, &DataConnection::asked, this,
            [this, plugin](const QString& id, qint64 from) {
              SendStream(plugin, id, from);
            });
    connect(plugin, &DataConnection::closed, this, [this, plugin] {
      plugins_.removeOne(plugin);
      plugin->deleteLater();
    });
    plugin->Send({{"type", "sources"}, {"sources", sources_}});
  }
}

void DataServer::SendStream(DataConnection* plugin, const QString& id,
                            qint64 from) {
  for (const std::shared_ptr<StreamMemory>& stream : streams_) {
    if (stream->id() != id) continue;
    plugin->SendStream(stream, from);
    return;
  }
  // It has ended too long ago or before a restart.
  plugin->Send({{"type", "ended"}, {"stream", id}, {"next", ""}});
}

void DataServer::OnSourcesChanged() {
  for (const Source* source : UsedSources()) {
    const std::shared_ptr<StreamMemory>& stream = source->memory();
    if (stream != nullptr && !streams_.contains(stream)) {
      streams_.append(stream);
    }
  }
  // The finder also tells about every second of streaming.
  const QJsonArray sources = Sources();
  if (sources == sources_) return;
  sources_ = sources;
  SendToAll({{"type", "sources"}, {"sources", sources_}});
}

QList<const Source*> DataServer::UsedSources() const {
  QList<const Source*> used;
  for (const SourceList* list : {finder_->devices(), finder_->streams()}) {
    for (const Source* source : list->sources()) {
      if (source->receiving() || source->lost()) used.append(source);
    }
  }
  return used;
}

QJsonArray DataServer::Sources() const {
  QJsonArray list;
  for (const Source* source : UsedSources()) {
    const std::shared_ptr<StreamMemory>& stream = source->memory();
    list.append(QJsonObject{{"name", source->name()},
                            {"type", source->type()},
                            {"lost", source->lost()},
                            {"stream", stream ? stream->id() : ""}});
  }
  return list;
}

void DataServer::SendToAll(const QJsonObject& message) {
  for (DataConnection* plugin : plugins_) plugin->Send(message);
}

}  // namespace yggdrasil
