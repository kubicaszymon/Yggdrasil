#ifndef YGGDRASIL_PLUGINS_ACQUISITION_AGENT_SEARCH_H_
#define YGGDRASIL_PLUGINS_ACQUISITION_AGENT_SEARCH_H_

#include <QHostAddress>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QUdpSocket>
#include <chrono>

namespace yggdrasil {

// Asks the whole network which agents are there. An agent is the program next
// to a device.
class AgentSearch : public QObject {
  Q_OBJECT

 public:
  // A packet can get lost, so one search asks a few times.
  static constexpr int kQuestions = 3;
  static constexpr std::chrono::seconds kPause{1};
  static constexpr std::chrono::milliseconds kDuration = kQuestions * kPause;

  explicit AgentSearch(QObject* parent = nullptr);

  bool running() const { return timer_.isActive(); }
  // A question for everybody does not go through a router, so the given
  // addresses are asked one by one.
  void Start(const QStringList& addresses);

 signals:
  void runningChanged();
  // One agent is found many times, once for every question and address.
  void found(const QString& id, const QHostAddress& address, quint16 port);

 private:
  void Ask();
  void ReadAnswers();
  void OnTimer();

  QUdpSocket socket_;
  QTimer timer_;
  QStringList addresses_;
  int questions_left_ = 0;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_ACQUISITION_AGENT_SEARCH_H_
