#include "plugins/acquisition/network_search.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QNetworkDatagram>
#include <QNetworkInterface>
#include <optional>
#include <utility>

#include "common/messages.h"

namespace yggdrasil {

namespace {

// Addresses that reach every computer in the same network.
QList<QHostAddress> CommonAddresses() {
  QList<QHostAddress> addresses;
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

NetworkSearch::NetworkSearch(QObject* parent) : QObject(parent) {
  connect(&socket_, &QUdpSocket::readyRead, this, &NetworkSearch::ReadAnswers);
  socket_.bind(QHostAddress::AnyIPv4);
  // The answers come all at once and wait here to be read. When there are many,
  // they do not fit in the usual size.
  socket_.setSocketOption(QAbstractSocket::ReceiveBufferSizeSocketOption,
                          1024 * 1024);
  connect(&timer_, &QTimer::timeout, this, &NetworkSearch::OnTimer);
  // The window shows how much time is left.
  timer_.setTimerType(Qt::PreciseTimer);
}

void NetworkSearch::Start(const QStringList& addresses) {
  if (running()) return;
  addresses_ = addresses;
  questions_left_ = kQuestions;
  Ask();
  timer_.start(kPause);
  emit runningChanged();
}

void NetworkSearch::Ask() {
  --questions_left_;
  const QByteArray agent_question =
      QJsonDocument(
          QJsonObject{{"type", "who is there"}, {"version", kAgentVersion}})
          .toJson(QJsonDocument::Compact);
  const QByteArray lsl_question = MakeLslQuestion(socket_.localPort());

  // This computer is first, it can be reached also without any network.
  QList<QHostAddress> computers = {QHostAddress(QHostAddress::LocalHost)};
  for (const QString& address : std::as_const(addresses_)) {
    computers.append(QHostAddress(address));
  }
  for (const QHostAddress& computer : std::as_const(computers)) {
    Send(agent_question, computer, kFirstAgentPort, kLastAgentPort);
    Send(lsl_question, computer, kFirstLslPort, kLastLslPort);
  }
  for (const QHostAddress& everybody : CommonAddresses()) {
    Send(agent_question, everybody, kFirstAgentPort, kLastAgentPort);
    Send(lsl_question, everybody, kLslPort, kLslPort);
  }
}

void NetworkSearch::Send(const QByteArray& question,
                         const QHostAddress& address, quint16 first_port,
                         quint16 last_port) {
  for (quint16 port = first_port; port <= last_port; ++port) {
    socket_.writeDatagram(question, address, port);
  }
}

void NetworkSearch::ReadAnswers() {
  while (socket_.hasPendingDatagrams()) {
    const QNetworkDatagram packet = socket_.receiveDatagram();
    const std::optional<LslAnswer> stream = ReadLslAnswer(packet.data());
    if (stream) {
      emit streamFound(*stream, packet.senderAddress());
      continue;
    }
    const QJsonObject answer = QJsonDocument::fromJson(packet.data()).object();
    const QString id = answer["agent"].toString();
    if (answer["type"].toString() != "here" || id.isEmpty()) continue;
    emit agentFound(id, packet.senderAddress(),
                    static_cast<quint16>(packet.senderPort()));
  }
}

void NetworkSearch::OnTimer() {
  if (questions_left_ > 0) {
    Ask();
  } else {
    timer_.stop();
    emit runningChanged();
  }
}

}  // namespace yggdrasil
