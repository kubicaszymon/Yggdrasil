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
// long as it answers.
class LslStream : public QObject {
  Q_OBJECT

 public:
  LslStream(const LslAnswer& stream, const QHostAddress& address,
            QObject* parent);

  QString uid() const { return uid_; }
  Source* source() const { return source_; }

 signals:
  // The stream has ended or does not respond.
  void closed();

 private:
  void ReadAnswers();

  const QString uid_;
  QUdpSocket socket_;
  QTimer alive_timer_;
  QTimer silence_;
  Source* source_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_ACQUISITION_LSL_STREAM_H_
