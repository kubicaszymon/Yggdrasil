#ifndef YGGDRASIL_PLUGINS_ACQUISITION_SHUTDOWN_H_
#define YGGDRASIL_PLUGINS_ACQUISITION_SHUTDOWN_H_

#include <QList>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QtQmlIntegration>

#include "plugins/acquisition/source.h"
#include "plugins/acquisition/source_list.h"

namespace yggdrasil {

// Ends the plugin, but first stops the devices that were started here.
class Shutdown : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("main() creates it")
  // The plugin is about to end, so nothing should be started any more.
  Q_PROPERTY(bool running READ running NOTIFY changed)
  // The user has to decide, because some devices do not answer.
  Q_PROPERTY(bool asking READ asking NOTIFY changed)
  // From tryAgain() until the time for the answers is over
  Q_PROPERTY(bool trying READ trying NOTIFY changed)
  // Names of the devices that have not stopped yet
  Q_PROPERTY(QStringList devices READ devices NOTIFY changed)

 public:
  explicit Shutdown(const SourceList* devices, QObject* parent = nullptr);

  bool running() const { return running_; }
  bool asking() const { return asking_; }
  bool trying() const { return trying_; }
  QStringList devices() const;

  void Start();
  // For the shutdown of Windows: waits here for the answers, but only a moment
  // and without the question.
  void StopAndWait();
  Q_INVOKABLE void tryAgain();

 signals:
  void changed();

 private:
  QList<Source*> StartedHere() const;
  void StopDevices();
  // Also true when nothing is left. A lost device cannot answer, so there is no
  // need to wait.
  bool AllLost() const;
  // Called after every change of a device.
  void Check();

  const SourceList* devices_;
  bool running_ = false;
  bool asking_ = false;
  bool trying_ = false;
  // Time for the answers
  QTimer timer_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_ACQUISITION_SHUTDOWN_H_
