#ifndef YGGDRASIL_PLUGINS_ACQUISITION_LSL_STREAM_H_
#define YGGDRASIL_PLUGINS_ACQUISITION_LSL_STREAM_H_

#include <QElapsedTimer>
#include <QHostAddress>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QUdpSocket>

#include "plugins/acquisition/lsl_messages.h"
#include "plugins/acquisition/source.h"

namespace yggdrasil {

// Watches one LSL stream of a program that has no agent. It is known only as
// long as it answers, but a connected one waits for the next answer.
class LslStream : public QObject {
  Q_OBJECT

 public:
  LslStream(const LslAnswer& stream, const QHostAddress& address,
            QObject* parent);

  QString uid() const { return stream_.uid; }
  Source* source() const { return source_; }
  // True for this stream after a restart of its program and for the same stream
  // of another copy of the program. The uid is another one then.
  bool LooksLike(const LslAnswer& stream) const;
  // Asks if it still works, that happens also by itself every second.
  void Ask();
  bool AnsweredSince(const QElapsedTimer& time) const {
    return !(last_answer_ < time);
  }
  // It answers again from this address, after a restart with another uid.
  void Return(const LslAnswer& stream, const QHostAddress& address);
  // For the return after a crash of the plugin
  QJsonObject Save() const;

 signals:
  // The stream has ended or does not respond, and nobody waits for it.
  void closed();

 private:
  void ReadAnswers();
  void OnSilence();

  LslAnswer stream_;
  // 127.0.0.1 for this computer
  QHostAddress address_;
  QUdpSocket socket_;
  QTimer alive_timer_;
  QTimer silence_;
  QElapsedTimer last_answer_;
  Source* source_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_ACQUISITION_LSL_STREAM_H_
