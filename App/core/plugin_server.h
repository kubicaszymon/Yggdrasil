#ifndef YGGDRASIL_CORE_PLUGIN_SERVER_H_
#define YGGDRASIL_CORE_PLUGIN_SERVER_H_

#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QTcpServer>
#include <QTcpSocket>
#include <QtQmlIntegration>

#include "core/plugin_list.h"

namespace yggdrasil {

// Waits for plugins and gives each connection to its Plugin object. A second
// Yggdrasil connects here too.
class PluginServer : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("main() creates the server")
  // Short reason why plugins cannot connect, empty when they can
  Q_PROPERTY(QString error READ error CONSTANT)

 public:
  PluginServer(quint16 port, PluginList* plugins, QObject* parent = nullptr);

  QString error() const { return error_; }

  // Asks the Yggdrasil that uses this port to show its window. Returns false
  // when there is no Yggdrasil.
  static bool ShowOther(quint16 port);

 signals:
  // The user has started Yggdrasil once more.
  void showRequested();

 private:
  void OnConnection();
  // The first message says who has connected.
  void ReadFirstMessage(QTcpSocket* socket);
  void Register(QTcpSocket* socket, const QJsonObject& message);

  PluginList* const plugins_;
  QTcpServer server_;
  QString error_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_CORE_PLUGIN_SERVER_H_
