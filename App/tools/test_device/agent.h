#ifndef YGGDRASIL_TOOLS_TEST_DEVICE_AGENT_H_
#define YGGDRASIL_TOOLS_TEST_DEVICE_AGENT_H_

#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QUdpSocket>
#include <QVariantList>
#include <QtQmlIntegration>

#include "tools/test_device/device.h"

namespace yggdrasil {

// Answers in the network like the program next to a real device.
class Agent : public QObject {
  Q_OBJECT
  QML_ELEMENT
  Q_PROPERTY(QString name READ name CONSTANT)
  Q_PROPERTY(yggdrasil::Device* device READ device CONSTANT)
  // The same number for UDP and TCP, each copy has its own one
  Q_PROPERTY(int port READ port CONSTANT)
  // Short reason why nobody can connect, empty when it is possible
  Q_PROPERTY(QString error READ error CONSTANT)
  // Network cards of this computer, each with "card" and "address"
  Q_PROPERTY(QVariantList addresses READ addresses NOTIFY addressesChanged)
  // Computers that are connected, each one once
  Q_PROPERTY(QStringList clients READ clients NOTIFY clientsChanged)

 public:
  explicit Agent(QObject* parent = nullptr);
  ~Agent() override;

  QString name() const { return name_; }
  Device* device() const { return device_; }
  int port() const { return server_.serverPort(); }
  QString error() const { return error_; }
  QVariantList addresses() const { return addresses_; }
  QStringList clients() const;

  // Nobody can reach the device. It works on and sends its data later.
  Q_INVOKABLE void setWifiLost(bool lost);
  // The signal has short breaks all the time.
  Q_INVOKABLE void setWeakWifi(bool weak);
  // The device is off, and starts anew when the battery is back.
  Q_INVOKABLE void setBatteryRemoved(bool removed);

 signals:
  void addressesChanged();
  void clientsChanged();
  void wifiReturned();

 private:
  // Returns false when this port is taken, for UDP or for TCP.
  bool Listen(quint16 port);
  void AnswerQuestions();
  void OnConnection();
  void OnMessage(QTcpSocket* client, const QJsonObject& message);
  // Nothing comes from the device and nothing reaches it.
  bool silent() const { return wifi_lost_ || battery_removed_; }
  // Sends nothing when the device is silent.
  void Send(QTcpSocket* client, const QJsonObject& message) const;
  // Tells one computer what the device is, what it does and what can be set.
  void SendDevices(QTcpSocket* client) const;
  void OnTimer();
  // A break of a weak Wi-Fi begins or ends.
  void OnWeakTimer();
  void UpdatePause();
  void UpdateAddresses();

  QUdpSocket udp_;
  QTcpServer server_;
  QList<QTcpSocket*> clients_;
  QTimer timer_;
  // Runs when the Wi-Fi is weak
  QTimer weak_timer_;
  bool wifi_lost_ = false;
  bool battery_removed_ = false;
  bool weak_break_ = false;

  QString id_;
  QString name_;
  Device* device_;
  QString error_;
  QVariantList addresses_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_TOOLS_TEST_DEVICE_AGENT_H_
