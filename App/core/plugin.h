#ifndef YGGDRASIL_CORE_PLUGIN_H_
#define YGGDRASIL_CORE_PLUGIN_H_

#include <QDir>
#include <QObject>
#include <QProcess>
#include <QString>
#include <QTimer>
#include <QtQmlIntegration>

namespace yggdrasil {

// A plugin described by its plugin.json and the process of this plugin.
class Plugin : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("PluginList creates the plugins")
  Q_PROPERTY(QString name READ name CONSTANT)
  Q_PROPERTY(Status status READ status NOTIFY statusChanged)
  // Short reason why the plugin does not work, empty when it is fine
  Q_PROPERTY(QString error READ error NOTIFY statusChanged)
  // True as long as the process exists
  Q_PROPERTY(bool alive READ alive NOTIFY statusChanged)

 public:
  enum Status {
    Broken,  // plugin.json is wrong, the plugin cannot be started
    Stopped,
    Running,
    Stopping,  // was asked to close
    Stuck,     // was asked to close and still runs after 10 seconds
  };
  Q_ENUM(Status)

  // Reads plugin.json from the folder.
  Plugin(const QDir& folder, QObject* parent);

  QString id() const { return id_; }
  QString name() const { return name_; }
  Status status() const { return status_; }
  QString error() const { return error_; }
  bool alive() const { return status_ != Broken && status_ != Stopped; }

  // A broken plugin is shown under the name of its folder.
  void SetBroken(const QString& reason);

  Q_INVOKABLE void start();
  // Asks the plugin to close.
  Q_INVOKABLE void stop();
  // Ends the process at once, the plugin cannot save anything.
  Q_INVOKABLE void forceStop();

 signals:
  void statusChanged();

 private:
  // Returns what is wrong with plugin.json, empty when nothing.
  QString ReadJson(const QDir& folder);
  QString Problem(const char* what) const;
  void OnFinished(int exit_code, QProcess::ExitStatus exit_status);
  void SetStatus(Status status, const QString& error = {});

  QString folder_name_;
  QString id_;
  QString name_;
  QString executable_;
  Status status_ = Broken;
  QString error_;
  QTimer stop_timer_;
  // The last one, because it still calls OnFinished() when it is destroyed
  QProcess process_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_CORE_PLUGIN_H_
