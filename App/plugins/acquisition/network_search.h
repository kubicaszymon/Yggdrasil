#ifndef YGGDRASIL_PLUGINS_ACQUISITION_NETWORK_SEARCH_H_
#define YGGDRASIL_PLUGINS_ACQUISITION_NETWORK_SEARCH_H_

#include <QByteArray>
#include <QHostAddress>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QUdpSocket>
#include <chrono>

#include "plugins/acquisition/lsl_messages.h"

namespace yggdrasil {

// Asks the whole network which agents and LSL streams are there. An agent is
// the program next to a device.
class NetworkSearch : public QObject {
  Q_OBJECT

 public:
  // A packet can get lost, so one search asks a few times.
  static constexpr int kQuestions = 3;
  static constexpr std::chrono::seconds kPause{1};
  static constexpr std::chrono::milliseconds kDuration = kQuestions * kPause;

  explicit NetworkSearch(QObject* parent = nullptr);

  bool running() const { return timer_.isActive(); }
  // A question for everybody does not go through a router, so the given
  // addresses are asked one by one.
  void Start(const QStringList& addresses);

 signals:
  void runningChanged();
  // One agent or stream is found many times, once for every question and
  // address.
  void agentFound(const QString& id, const QHostAddress& address, quint16 port);
  void streamFound(const yggdrasil::LslAnswer& stream,
                   const QHostAddress& address);

 private:
  void Ask();
  void AskStreams();
  // The computers that are asked one by one
  QList<QHostAddress> Computers() const;
  void Send(const QByteArray& question, const QHostAddress& address,
            quint16 first_port, quint16 last_port);
  void ReadAnswers();
  void OnTimer();

  QUdpSocket socket_;
  QTimer timer_;
  QStringList addresses_;
  int questions_left_ = 0;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_ACQUISITION_NETWORK_SEARCH_H_
