#ifndef YGGDRASIL_PLUGINS_ACQUISITION_AGENT_CONNECTION_H_
#define YGGDRASIL_PLUGINS_ACQUISITION_AGENT_CONNECTION_H_

#include <QHash>
#include <QHostAddress>
#include <QJsonArray>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTcpSocket>
#include <QTimer>

#include "plugins/acquisition/source.h"

namespace yggdrasil {

// Connects Acquisition with one agent. Its devices are known only as long as
// the connection works.
class AgentConnection : public QObject {
  Q_OBJECT

 public:
  explicit AgentConnection(QObject* parent = nullptr);
  ~AgentConnection() override;

  void Open(const QHostAddress& address, quint16 port);

  // All addresses from which the agent has answered
  const QStringList& addresses() const { return addresses_; }
  void AddAddress(const QString& address);

 signals:
  void added(yggdrasil::Source* source);
  // The source is deleted a moment later.
  void removed(yggdrasil::Source* source);
  // The agent has ended, does not respond or could not be reached.
  void closed();

 private:
  void ReadMessages();
  void OnStateChanged(QAbstractSocket::SocketState state);
  void UpdateSources(const QJsonArray& devices);

  QTcpSocket socket_;
  QTimer alive_timer_;
  QTimer silence_;
  QStringList addresses_;
  // By the id of the device
  QHash<QString, Source*> sources_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_ACQUISITION_AGENT_CONNECTION_H_
