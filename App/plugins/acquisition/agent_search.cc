#include "plugins/acquisition/agent_search.h"

#include <QByteArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QNetworkDatagram>
#include <QNetworkInterface>
#include <utility>

#include "common/messages.h"

namespace yggdrasil {

namespace {

// Addresses that reach every computer in the same network.
QList<QHostAddress> CommonAddresses() {
  // This computer is first, it can be reached also without any network.
  QList<QHostAddress> addresses = {QHostAddress(QHostAddress::LocalHost)};
  // Every card is asked separately, because Windows sends a packet for
  // everybody (255.255.255.255) only through one of them.
  for (const QNetworkInterface& card : QNetworkInterface::allInterfaces()) {
    if (!card.flags().testFlag(QNetworkInterface::IsRunning)) continue;
    if (card.flags().testFlag(QNetworkInterface::IsLoopBack)) continue;
    for (const QNetworkAddressEntry& entry : card.addressEntries()) {
      if (!entry.broadcast().isNull()) addresses.append(entry.broadcast());
    }
  }
  return addresses;
}

}  // namespace

AgentSearch::AgentSearch(QObject* parent) : QObject(parent) {
  connect(&socket_, &QUdpSocket::readyRead, this, &AgentSearch::ReadAnswers);
  socket_.bind(QHostAddress::AnyIPv4);
  connect(&timer_, &QTimer::timeout, this, &AgentSearch::OnTimer);
  // The window shows how much time is left.
  timer_.setTimerType(Qt::PreciseTimer);
}

void AgentSearch::Start(const QStringList& addresses) {
  if (running()) return;
  addresses_ = addresses;
  questions_left_ = kQuestions;
  Ask();
  timer_.start(kPause);
  emit runningChanged();
}

void AgentSearch::Ask() {
  --questions_left_;
  const QByteArray question =
      QJsonDocument(
          QJsonObject{{"type", "who is there"}, {"version", kAgentVersion}})
          .toJson(QJsonDocument::Compact);
  QList<QHostAddress> addresses = CommonAddresses();
  for (const QString& address : std::as_const(addresses_)) {
    addresses.append(QHostAddress(address));
  }
  for (const QHostAddress& address : std::as_const(addresses)) {
    for (quint16 port = kFirstAgentPort; port <= kLastAgentPort; ++port) {
      socket_.writeDatagram(question, address, port);
    }
  }
}

void AgentSearch::ReadAnswers() {
  while (socket_.hasPendingDatagrams()) {
    const QNetworkDatagram packet = socket_.receiveDatagram();
    const QJsonObject answer = QJsonDocument::fromJson(packet.data()).object();
    const QString id = answer["agent"].toString();
    if (answer["type"].toString() != "here" || id.isEmpty()) continue;
    emit found(id, packet.senderAddress(),
               static_cast<quint16>(packet.senderPort()));
  }
}

void AgentSearch::OnTimer() {
  if (questions_left_ > 0) {
    Ask();
  } else {
    timer_.stop();
    emit runningChanged();
  }
}

}  // namespace yggdrasil
