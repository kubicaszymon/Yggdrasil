#ifndef YGGDRASIL_CORE_PLUGIN_H_
#define YGGDRASIL_CORE_PLUGIN_H_

#include <QDir>
#include <QElapsedTimer>
#include <QJsonObject>
#include <QObject>
#include <QProcess>
#include <QString>
#include <QTcpSocket>
#include <QTimer>
#include <QtQmlIntegration>

#include "core/plugin_options.h"

namespace yggdrasil {

// A plugin described by its plugin.json, its process and its connection.
class Plugin : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("PluginList creates the plugins")
  Q_PROPERTY(QString name READ name CONSTANT)
  // Null when the plugin is broken
  Q_PROPERTY(yggdrasil::PluginOptions* options READ options CONSTANT)
  Q_PROPERTY(Status status READ status NOTIFY statusChanged)
  // Short reason why the plugin does not work, empty when it is fine
  Q_PROPERTY(QString error READ error NOTIFY statusChanged)
  // True as long as the plugin has not ended
  Q_PROPERTY(bool alive READ alive NOTIFY statusChanged)
  Q_PROPERTY(bool canStop READ can_stop NOTIFY statusChanged)
  // How many times the core has restarted the plugin since its start
  Q_PROPERTY(int restarts READ restarts NOTIFY statusChanged)

 public:
  enum Status {
    Broken,  // plugin.json is wrong, the plugin cannot be started
    Stopped,
    Starting,  // the process runs, but it has not registered yet
    Running,
    NotResponding,
    Restarting,  // has failed and waits a moment for its next start
    Stopping,    // was asked to close or closes by itself
    Stuck,       // still runs after 10 seconds of closing
  };
  Q_ENUM(Status)

  // Reads plugin.json from the folder. The port of the core is given to the
  // plugin when it starts.
  Plugin(const QDir& folder, quint16 core_port, QObject* parent);

  QString id() const { return id_; }
  QString name() const { return name_; }
  PluginOptions* options() const { return options_; }
  Status status() const { return status_; }
  QString error() const { return error_; }
  bool alive() const { return status_ != Broken && status_ != Stopped; }
  bool can_stop() const;
  int restarts() const { return restarts_; }
  // Has crashed, does not respond or could not be started
  bool failed() const { return status_ != Broken && !error_.isEmpty(); }
  bool connected() const { return socket_ != nullptr; }

  // A broken plugin is shown under the name of its folder.
  void SetBroken(const QString& reason);

  // Takes over the connection of a plugin that has registered. The core does
  // not have to be the one that started this process.
  void SetConnection(QTcpSocket* socket, const QJsonObject& registration);
  // Other plugins can connect to this port, 0 when they cannot.
  quint16 port() const { return port_; }
  // Tells this plugin the port of another one.
  void SendPort(const QString& plugin, quint16 port);

  Q_INVOKABLE void start();
  // Asks the plugin to close.
  Q_INVOKABLE void stop();
  // Ends the process at once, the plugin cannot save anything.
  Q_INVOKABLE void forceStop();

 signals:
  void statusChanged();
  // This plugin wants to connect to another one.
  void portRequested(const QString& plugin);

 private:
  // Returns what is wrong with plugin.json, empty when nothing.
  QString ReadJson(const QDir& folder);
  void Launch();
  void Kill();
  bool RestartAllowed() const;
  void ReadMessages();
  void DropConnection();

  void OnDisconnected();
  void OnFinished(int exit_code, QProcess::ExitStatus exit_status);
  void OnStartFailed(const char* what);
  // Restarts the plugin or leaves it to the user.
  void OnCrash(const QString& reason);
  void OnTimeout();
  void OnOptionsChanged();

  void SetStatus(Status status, const QString& error = {});
  // Every status has at most one time limit.
  void StartTimer();
  void Log(const QString& text) const;

  const quint16 core_port_;
  QString folder_name_;
  QString id_;
  QString name_;
  QString executable_;
  PluginOptions* options_ = nullptr;

  Status status_ = Broken;
  QString error_;
  QTimer timer_;
  QTcpSocket* socket_ = nullptr;
  qint64 process_id_ = 0;  // of the connected plugin
  quint16 port_ = 0;
  bool own_process_ = true;  // the connected plugin runs in process_
  bool by_hand_ = false;     // the user has started it, e.g. from CLion
  bool timed_out_ = false;   // ended, because it did not respond
  QElapsedTimer work_time_;
  int failures_ = 0;  // in a row
  int restarts_ = 0;
  // The last one, because it still calls OnFinished() when it is destroyed
  QProcess process_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_CORE_PLUGIN_H_
