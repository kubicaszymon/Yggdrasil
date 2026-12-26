#ifndef YGGDRASIL_TOOLS_TEST_DEVICE_DEVICE_H_
#define YGGDRASIL_TOOLS_TEST_DEVICE_DEVICE_H_

#include <QJsonObject>
#include <QObject>
#include <QProcess>
#include <QString>
#include <QStringList>
#include <QtQmlIntegration>

namespace yggdrasil {

// The amplifier. Its signal comes from a second copy of this program, like on
// the Pi, where the agent starts another program too.
class Device : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("The agent creates the device")
  Q_PROPERTY(QString name READ name CONSTANT)
  // "ready", "starting", "streaming" or "no hardware"
  Q_PROPERTY(QString state READ state NOTIFY changed)
  // Settings of the last Start, they stay after Stop
  Q_PROPERTY(int rate READ rate NOTIFY changed)
  Q_PROPERTY(QStringList channels READ channels NOTIFY changed)
  // Everything that can be chosen
  Q_PROPERTY(QStringList allChannels READ all_channels CONSTANT)

 public:
  static constexpr char kId[] = "eeg";

  Device(const QString& name, const QString& source_id, QObject* parent);
  ~Device() override;

  QString name() const { return name_; }
  QString state() const { return state_; }
  int rate() const { return rate_; }
  QStringList channels() const { return channels_; }
  QStringList all_channels() const;

  // What the amplifier says about itself: its name, its state and what can be
  // set. Acquisition builds its form from it.
  QJsonObject Describe() const;
  // Returns the reason when these values are refused, otherwise nothing.
  QString Start(const QJsonObject& values);
  // A user wants it, so nobody should start the device again by itself.
  void Stop();
  // The battery is back, so the device starts anew and is ready.
  void Restart();
  // Pauses the second copy, so its signal comes later.
  void SetPaused(bool paused);

  // From the next start it works with another rate and other electrodes.
  Q_INVOKABLE void setOtherElectrodes(bool on) { other_electrodes_ = on; }
  Q_INVOKABLE void setRefusing(bool on) { refusing_ = on; }
  // The agent works on, but it cannot see the amplifier.
  Q_INVOKABLE void setUnplugged(bool on);
  // The stream works on without samples.
  Q_INVOKABLE void setSilent(bool on);

 signals:
  void changed();

 private:
  void SetState(const QString& state);
  void OnSenderEnded();
  // Says if there are samples.
  void TellSender();

  const QString name_;
  // The name of its LSL stream
  const QString source_id_;
  QString state_ = "ready";
  int rate_ = 1000;
  QStringList channels_;
  QProcess sender_;
  bool stopped_by_user_ = false;
  bool paused_ = false;
  bool other_electrodes_ = false;
  bool refusing_ = false;
  bool unplugged_ = false;
  bool silent_ = false;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_TOOLS_TEST_DEVICE_DEVICE_H_
