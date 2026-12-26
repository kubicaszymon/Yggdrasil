#include "plugins/acquisition/lsl_stream.h"

#include <QNetworkDatagram>
#include <QNetworkInterface>
#include <optional>

#include "common/messages.h"

namespace yggdrasil {
namespace {

// 127.0.0.1 works also when the network is switched off.
QHostAddress Target(const QHostAddress& address) {
  const bool here = QNetworkInterface::allAddresses().contains(address);
  return here ? QHostAddress(QHostAddress::LocalHost) : address;
}

}  // namespace

LslStream::LslStream(const LslAnswer& stream, const QHostAddress& address,
                     QObject* parent)
    : QObject(parent),
      stream_(stream),
      address_(Target(address)),
      source_(new Source(stream, address_, this)) {
  connect(source_, &Source::streamEnded, this, &LslStream::OnSilence);
  connect(source_, &Source::abandoned, this, &LslStream::closed);

  connect(&socket_, &QUdpSocket::readyRead, this, &LslStream::ReadAnswers);
  socket_.bind(QHostAddress::AnyIPv4);
  connect(&alive_timer_, &QTimer::timeout, this, &LslStream::Ask);
  alive_timer_.start(kAliveInterval);
  silence_.setSingleShot(true);
  connect(&silence_, &QTimer::timeout, this, &LslStream::OnSilence);
  silence_.start(kSilenceLimit);
  last_answer_.start();
}

bool LslStream::LooksLike(const LslAnswer& stream) const {
  const bool same =
      stream.hostname == stream_.hostname && stream.name == stream_.name &&
      stream.type == stream_.type && stream.source_id == stream_.source_id;
  if (!stream.source_id.isEmpty()) return same;
  // Without an id more has to be the same.
  return same && stream.rate == stream_.rate &&
         stream.channel_count == stream_.channel_count;
}

void LslStream::Return(const LslAnswer& stream, const QHostAddress& address) {
  stream_ = stream;
  address_ = Target(address);
  silence_.start();
  last_answer_.start();
  source_->Update(stream_, address_);
}

QJsonObject LslStream::Save() const {
  QJsonObject saved = source_->Save();
  saved["lsl"] = stream_.description;
  return saved;
}

void LslStream::Ask() {
  socket_.writeDatagram(MakeLslQuestion(socket_.localPort()), address_,
                        stream_.port);
}

void LslStream::ReadAnswers() {
  while (socket_.hasPendingDatagrams()) {
    const std::optional<LslAnswer> answer =
        ReadLslAnswer(socket_.receiveDatagram().data());
    // Another stream can have the same port later.
    if (!answer || answer->uid != stream_.uid) continue;
    silence_.start();
    last_answer_.start();
    source_->Update(stream_, address_);
  }
}

void LslStream::OnSilence() {
  if (source_->in_use()) {
    source_->LoseContact();
  } else {
    emit closed();
  }
}

}  // namespace yggdrasil
