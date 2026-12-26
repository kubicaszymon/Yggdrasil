#ifndef YGGDRASIL_PLUGINS_ACQUISITION_AGENT_CONNECTION_H_
#define YGGDRASIL_PLUGINS_ACQUISITION_AGENT_CONNECTION_H_

#include <QHash>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QTcpSocket>
#include <QTimer>

#include "plugins/acquisition/source.h"

namespace yggdrasil {

// Connects Acquisition with one agent. Its devices are known only as long as
// the connection works, but those in use wait for the next one.
class AgentConnection : public QObject {
  Q_OBJECT

 public:
  explicit AgentConnection(QObject* parent = nullptr);
  ~AgentConnection() override;

  // Can be called again after the connection has ended.
  void Open(const QHostAddress& address, quint16 port);
  // True from Open() until the connection ends
  bool running() const {
    return socket_.state() != QAbstractSocket::UnconnectedState;
  }

  // The devices in use, for the return after a crash of the plugin
  QJsonArray Save() const;
  void Restore(const QJsonArray& devices);

 signals:
  void added(yggdrasil::Source* source);
  // The source is deleted a moment later.
  void removed(yggdrasil::Source* source);
  // The agent has ended, does not respond or could not be reached, and no
  // device waits for it.
  void closed();

 private:
  void ReadMessages();
  void OnStateChanged(QAbstractSocket::SocketState state);
  void UpdateSources(const QJsonArray& devices);
  Source* MakeSource(const QJsonObject& device, const QHostAddress& address);
  void Remove(const QString& id);
  void CloseWhenEmpty();

  QTcpSocket socket_;
  QTimer alive_timer_;
  QTimer silence_;
  // By the id of the device
  QHash<QString, Source*> sources_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_ACQUISITION_AGENT_CONNECTION_H_
