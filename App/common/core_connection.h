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

 signals:
  // The core is closing this plugin. A plugin that uses this signal must end by
  // itself, all others are closed at once.
  void shutDownRequested();

 private:
  // Sends "alive" or tries to connect, also when the core comes back.
  void OnTimer();
  void ReadMessages();

  const QString id_;
  const quint16 port_;
  bool refused_ = false;
  QTcpSocket socket_;
  QTimer timer_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_COMMON_CORE_CONNECTION_H_
