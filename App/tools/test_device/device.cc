#include "tools/test_device/device.h"

#include <QJsonArray>
#include <QJsonValue>
#include <chrono>

namespace yggdrasil {
namespace {

// A real amplifier needs a moment too.
constexpr std::chrono::seconds kStartTime(1);

QJsonArray Rates() { return {500, 1000, 2000, 4000, 8000, 16000}; }

// The same names and order as in libperun32
QStringList Electrodes() {
  return {"Fp1", "Fp2", "F7", "F3", "Fz", "F4", "F8", "M1",
          "T3",  "C3",  "Cz", "C4", "T4", "M2", "T5", "P3",
          "Pz",  "P4",  "T6", "O1", "O2", "A1", "A2", "AFz/GND"};
}

}  // namespace

Device::Device(const QString& name, QObject* parent)
    : QObject(parent), name_(name), channels_(Electrodes()) {
  start_timer_.setSingleShot(true);
  connect(&start_timer_, &QTimer::timeout, this,
          [this] { SetState("streaming"); });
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
  return {{"id", kId},
          {"name", name_},
          {"type", "EEG"},
          {"kind", "EEG amplifier"},
          {"state", state_},
          {"settings", QJsonArray{rate_setting, channels_setting}}};
}

QString Device::Start(const QJsonObject& values) {
  if (state_ != "ready") return "Already started";
  if (!Rates().contains(values["rate"])) return "Wrong sampling rate";
  const QJsonArray wanted = values["channels"].toArray();
  if (wanted.isEmpty()) return "Choose at least one channel";
  QStringList channels = all_channels();
  channels.removeIf(
      [&wanted](const QString& channel) { return !wanted.contains(channel); });
  if (channels.size() != wanted.size()) return "Wrong channels";

  rate_ = values["rate"].toInt();
  channels_ = channels;
  start_timer_.start(kStartTime);
  SetState("starting");
  return "";
}

void Device::Stop() {
  if (state_ == "ready") return;
  start_timer_.stop();
  SetState("ready");
}

void Device::SetState(const QString& state) {
  state_ = state;
  emit changed();
}

}  // namespace yggdrasil
