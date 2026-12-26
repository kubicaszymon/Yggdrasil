#ifndef YGGDRASIL_PLUGINS_ACQUISITION_LSL_STREAM_H_
#define YGGDRASIL_PLUGINS_ACQUISITION_LSL_STREAM_H_

#include <QHostAddress>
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
  // True when this stream is lost and the given one is the same after a restart
  // of its program. The uid is another one then.
  bool IsRestarted(const LslAnswer& stream) const;
  // The lost stream answers from this address.
  void Return(const LslAnswer& stream, const QHostAddress& address);

 signals:
  // The stream has ended or does not respond, and nobody waits for it.
  void closed();

 private:
  void Ask();
  void ReadAnswers();
  void OnSilence();

  LslAnswer stream_;
  // 127.0.0.1 for this computer
  QHostAddress address_;
  QUdpSocket socket_;
  QTimer alive_timer_;
  QTimer silence_;
  Source* source_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_ACQUISITION_LSL_STREAM_H_
