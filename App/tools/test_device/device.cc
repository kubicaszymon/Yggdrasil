#include "tools/test_device/device.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonValue>

#include "tools/test_device/process_pause.h"
#include "tools/test_device/signal_sender.h"

namespace yggdrasil {
namespace {

QJsonArray Rates() { return {500, 1000, 2000, 4000, 8000, 16000}; }

// The same names and order as in libperun32
QStringList Electrodes() {
  return {"Fp1", "Fp2", "F7", "F3", "Fz", "F4", "F8", "M1",
          "T3",  "C3",  "Cz", "C4", "T4", "M2", "T5", "P3",
          "Pz",  "P4",  "T6", "O1", "O2", "A1", "A2", "AFz/GND"};
}

// Like after a change of the cap: two are missing and one is new.
QStringList OtherElectrodes() {
  QStringList electrodes = Electrodes();
  electrodes.removeAll("Cz");
  electrodes.removeAll("Pz");
  return electrodes << "Aux1";
}

}  // namespace

Device::Device(const QString& name, const QString& source_id, QObject* parent)
    : QObject(parent),
      name_(name),
      source_id_(source_id),
      channels_(Electrodes()) {
  EndChildrenWithThisProcess();
  // The messages of LSL go to the console of CLion.
  sender_.setProcessChannelMode(QProcess::ForwardedErrorChannel);
  // It writes one line, when its stream is there.
  connect(&sender_, &QProcess::readyRead, this,
          [this] { SetState("streaming"); });
  connect(&sender_, &QProcess::stateChanged, this,
          [this](QProcess::ProcessState state) {
            if (state == QProcess::NotRunning) OnSenderEnded();
          });
}

Device::~Device() {
  // The process ends with this object and must not call it any more.
  sender_.disconnect(this);
  sender_.kill();
  sender_.waitForFinished();
}

QStringList Device::all_channels() const {
  QStringList channels = Electrodes();
  for (int i = 1; i <= 8; ++i) channels.append(QString("Aux%1").arg(i));
  return channels;
}

QJsonObject Device::Describe() const {
  const QJsonObject rate_setting = {
      {"id", "rate"},  {"name", "Sampling rate"}, {"unit", "Hz"},
      {"kind", "one"}, {"options", Rates()},      {"value", rate_}};
  const QJsonObject channels_setting = {
      {"id", "channels"},
      {"name", "Channels"},
      {"kind", "many"},
      {"labelscheme", "10-20"},
      {"options", QJsonArray::fromStringList(all_channels())},
      {"value", QJsonArray::fromStringList(channels_)}};
  QJsonObject description = {
      {"id", kId},
      {"name", name_},
      {"type", "EEG"},
      {"kind", "EEG amplifier"},
      {"state", state_},
      {"stoppedByUser", stopped_by_user_},
      {"settings", QJsonArray{rate_setting, channels_setting}}};
  // Acquisition finds the stream by it.
  if (state_ == "streaming") description["source_id"] = source_id_;
  return description;
}

QString Device::Start(const QJsonObject& values) {
  if (unplugged_) return "The amplifier is not connected";
  if (state_ != "ready") return "Already started";
  if (refusing_) return "The amplifier does not answer";
  if (!Rates().contains(values["rate"])) return "Wrong sampling rate";
  const QJsonArray wanted = values["channels"].toArray();
  if (wanted.isEmpty()) return "Choose at least one channel";
  QStringList channels = all_channels();
  channels.removeIf(
      [&wanted](const QString& channel) { return !wanted.contains(channel); });
  if (channels.size() != wanted.size()) return "Wrong channels";

  rate_ = values["rate"].toInt();
  channels_ = channels;
  if (other_electrodes_) {
    rate_ = rate_ == 500 ? 1000 : 500;
    channels_ = OtherElectrodes();
  }
  stopped_by_user_ = false;
  SetState("starting");
  // SendSignal() reads them in the same order.
  sender_.start(
      QCoreApplication::applicationFilePath(),
      QStringList{kSendSignal, name_, source_id_, QString::number(rate_)} +
          channels_);
  TellSender();
  return "";
}

void Device::Stop() {
  stopped_by_user_ = true;
  // The device is ready when the process has really ended.
  sender_.kill();
}

void Device::Restart() {
  sender_.kill();
  sender_.waitForFinished();
}

void Device::SetPaused(bool paused) {
  if (paused == paused_) return;
  paused_ = paused;
  if (sender_.state() == QProcess::NotRunning) return;
  SetProcessPaused(sender_.processId(), paused);
}

void Device::setUnplugged(bool on) {
  unplugged_ = on;
  if (sender_.state() == QProcess::NotRunning) {
    OnSenderEnded();
  } else {
    sender_.kill();
  }
}

void Device::setSilent(bool on) {
  silent_ = on;
  if (sender_.state() != QProcess::NotRunning) TellSender();
}

void Device::OnSenderEnded() { SetState(unplugged_ ? "no hardware" : "ready"); }

void Device::TellSender() { sender_.putChar(silent_ ? kSilence : kSamples); }

void Device::SetState(const QString& state) {
  state_ = state;
  emit changed();
}

}  // namespace yggdrasil
