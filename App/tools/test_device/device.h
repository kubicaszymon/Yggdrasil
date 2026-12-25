#ifndef YGGDRASIL_TOOLS_TEST_DEVICE_DEVICE_H_
#define YGGDRASIL_TOOLS_TEST_DEVICE_DEVICE_H_

#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QtQmlIntegration>

namespace yggdrasil {

// The amplifier. It can be started and stopped, but it sends no signal yet.
class Device : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("The agent creates the device")
  Q_PROPERTY(QString name READ name CONSTANT)
  // "ready", "starting" or "streaming"
  Q_PROPERTY(QString state READ state NOTIFY changed)
  // Settings of the last Start, they stay after Stop
  Q_PROPERTY(int rate READ rate NOTIFY changed)
  Q_PROPERTY(QStringList channels READ channels NOTIFY changed)
  // Everything that can be chosen
  Q_PROPERTY(QStringList allChannels READ all_channels CONSTANT)

 public:
  static constexpr char kId[] = "eeg";

  Device(const QString& name, QObject* parent);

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
  void Stop();

 signals:
  void changed();

 private:
  void SetState(const QString& state);

  const QString name_;
  QString state_ = "ready";
  int rate_ = 1000;
  QStringList channels_;
  QTimer start_timer_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_TOOLS_TEST_DEVICE_DEVICE_H_
