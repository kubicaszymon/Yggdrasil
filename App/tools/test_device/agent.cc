#include "tools/test_device/agent.h"

#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkDatagram>
#include <QNetworkInterface>
#include <QSysInfo>
#include <QVariantMap>

#include "common/messages.h"

namespace yggdrasil {

Agent::Agent(QObject* parent) : QObject(parent) {
  connect(&udp_, &QUdpSocket::readyRead, this, &Agent::AnswerQuestions);
  connect(&server_, &QTcpServer::newConnection, this, &Agent::OnConnection);

  quint16 port = kFirstAgentPort;
  while (port <= kLastAgentPort && !Listen(port)) ++port;
  if (port > kLastAgentPort) {
    error_ = QString("No free port from %1 to %2")
                 .arg(kFirstAgentPort)
                 .arg(kLastAgentPort);
  }

  // Several copies can run at once, the port gives each one its number.
  const int number = port - kFirstAgentPort + 1;
  const QString suffix = number == 1 ? "" : QString(" %1").arg(number);
  id_ = "test-" + QSysInfo::machineHostName() + "-" + QString::number(number);
  name_ = "Test device" + suffix;
  device_ = new Device("Perun32 test" + suffix, id_ + "-" + Device::kId, this);
  connect(device_, &Device::changed, this, [this] {
    for (QTcpSocket* client : clients_) SendDevices(client);
  });

  UpdateAddresses();
  connect(&timer_, &QTimer::timeout, this, &Agent::OnTimer);
  timer_.start(kAliveInterval);
}

Agent::~Agent() {
  // Sockets that close with the server must not call a deleted agent.
  for (QTcpSocket* client : clients_) client->disconnect(this);
}

QStringList Agent::clients() const {
  QStringList names;
  for (const QTcpSocket* client : clients_) {
    const QHostAddress address = client->peerAddress();
    // Inside one computer both sides have the same address.
    names.append(address == client->localAddress() ? "This computer"
                                                   : address.toString());
  }
  names.removeDuplicates();
  return names;
}

bool Agent::Listen(quint16 port) {
  // DontShareAddress: the next copy must not take the same port.
  if (udp_.bind(QHostAddress::AnyIPv4, port, QUdpSocket::DontShareAddress) &&
      server_.listen(QHostAddress::AnyIPv4, port)) {
    return true;
  }
  udp_.close();
  return false;
}

void Agent::AnswerQuestions() {
  while (udp_.hasPendingDatagrams()) {
    const QNetworkDatagram packet = udp_.receiveDatagram();
    const QJsonObject question =
        QJsonDocument::fromJson(packet.data()).object();
    if (question["type"].toString() != "who is there") continue;
    const QJsonObject answer = {{"type", "here"},
                                {"version", kAgentVersion},
                                {"agent", id_},
                                {"name", name_}};
    udp_.writeDatagram(QJsonDocument(answer).toJson(QJsonDocument::Compact),
                       packet.senderAddress(), packet.senderPort());
  }
}

void Agent::OnConnection() {
  while (QTcpSocket* client = server_.nextPendingConnection()) {
    // Our messages are short, so a longer one cannot fill the memory.
    client->setReadBufferSize(65536);
    // A broken Wi-Fi gives no error, only silence.
    auto* silence = new QTimer(client);
    connect(silence, &QTimer::timeout, client, &QTcpSocket::abort);
    silence->start(kSilenceLimit);
    connect(client, &QTcpSocket::readyRead, this, [this, client, silence] {
      while (client->canReadLine()) {
        OnMessage(client, ReadMessage(client));
        silence->start();
      }
    });
    connect(client, &QTcpSocket::disconnected, this, [this, client] {
      clients_.removeOne(client);
      client->deleteLater();
      emit clientsChanged();
    });

    clients_.append(client);
    emit clientsChanged();
    SendDevices(client);
  }
}

void Agent::OnMessage(QTcpSocket* client, const QJsonObject& message) {
  // "alive" is not about a device.
  if (message["device"].toString() != Device::kId) return;
  const QString type = message["type"].toString();
  if (type == "start") {
    const QString refusal = device_->Start(message["values"].toObject());
    if (refusal.isEmpty()) return;
    WriteMessage(
        client,
        {{"type", "refused"}, {"device", Device::kId}, {"reason", refusal}});
  } else if (type == "stop") {
    device_->Stop();
  }
}

void Agent::SendDevices(QTcpSocket* client) const {
  WriteMessage(client, {{"type", "devices"},
                        {"devices", QJsonArray{device_->Describe()}}});
}

void Agent::OnTimer() {
  for (QTcpSocket* client : clients_) WriteMessage(client, {{"type", "alive"}});
  UpdateAddresses();
}

void Agent::UpdateAddresses() {
  QVariantList addresses;
  for (const QNetworkInterface& card : QNetworkInterface::allInterfaces()) {
    if (!card.flags().testFlag(QNetworkInterface::IsRunning)) continue;
    if (card.flags().testFlag(QNetworkInterface::IsLoopBack)) continue;
    for (const QNetworkAddressEntry& entry : card.addressEntries()) {
      if (entry.ip().protocol() != QHostAddress::IPv4Protocol) continue;
      addresses.append(QVariantMap{{"card", card.humanReadableName()},
                                   {"address", entry.ip().toString()}});
    }
  }
  if (addresses == addresses_) return;
  addresses_ = addresses;
  emit addressesChanged();
}

}  // namespace yggdrasil
