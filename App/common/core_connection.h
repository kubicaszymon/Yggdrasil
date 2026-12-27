#ifndef YGGDRASIL_COMMON_CORE_CONNECTION_H_
#define YGGDRASIL_COMMON_CORE_CONNECTION_H_

#include <QObject>
#include <QString>
#include <QTcpSocket>
#include <QTimer>

namespace yggdrasil {

// Connects a plugin with the core. Every plugin creates one such object in
// main(). The core sees then that the plugin lives and can close it.
class CoreConnection : public QObject {
  Q_OBJECT

 public:
  // The id is the same as in plugin.json.
  explicit CoreConnection(const QString& id, QObject* parent = nullptr);

  // True when the core has started the plugin again by itself, for example
  // after a crash.
  bool restarted() const;
  // True when the plugin ends because the core did not accept it, for example
  // because another copy already runs.
  bool refused() const { return refused_; }

  // Other plugins can connect to this port. Call it before the event loop.
  void set_port(quint16 port) { plugin_port_ = port; }
  // Asks the core for the port of another plugin. Nothing comes back when that
  // plugin does not run.
  void FindPlugin(const QString& id);

 signals:
  // The answer to FindPlugin()
  void pluginFound(const QString& id, quint16 port);
  // The core is closing this plugin. A plugin that uses this signal must end by
  // itself, all others are closed at once.
  void shutDownRequested();

 private:
  // Sends "alive" or tries to connect, also when the core comes back.
  void OnTimer();
  void ReadMessages();

  const QString id_;
  const quint16 port_;
  quint16 plugin_port_ = 0;
  bool refused_ = false;
  QTcpSocket socket_;
  QTimer timer_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_COMMON_CORE_CONNECTION_H_
