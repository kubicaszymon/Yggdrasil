#include "plugins/acquisition/shutdown.h"

#include <QCoreApplication>
#include <algorithm>
#include <chrono>

namespace yggdrasil {
namespace {

// A device that does not stop in this time does not answer.
constexpr std::chrono::seconds kAnswerLimit(5);

}  // namespace

Shutdown::Shutdown(const SourceList* devices, QObject* parent)
    : QObject(parent), devices_(devices) {
  timer_.setSingleShot(true);
  connect(&timer_, &QTimer::timeout, this, [this] {
    asking_ = true;
    trying_ = false;
    emit changed();
  });
}

QStringList Shutdown::devices() const {
  QStringList names;
  for (const Source* device : StartedHere()) names.append(device->name());
  return names;
}

void Shutdown::Start() {
  if (running_) return;
  running_ = true;
  StopDevices();
  for (const Source* device : StartedHere()) {
    connect(device, &Source::changed, this, &Shutdown::Check);
  }
  Check();
}

void Shutdown::tryAgain() {
  trying_ = true;
  StopDevices();
  emit changed();
}

QList<Source*> Shutdown::StartedHere() const {
  QList<Source*> devices = devices_->sources();
  devices.removeIf(
      [](const Source* device) { return !device->started_here(); });
  return devices;
}

void Shutdown::StopDevices() {
  for (Source* device : StartedHere()) device->stop();
  timer_.start(kAnswerLimit);
}

void Shutdown::Check() {
  const QList<Source*> devices = StartedHere();
  if (devices.isEmpty()) {
    // Unlike quit(), no window can refuse it.
    QCoreApplication::exit(0);
    return;
  }
  // A lost device cannot answer, so there is no need to wait.
  if (std::all_of(devices.begin(), devices.end(),
                  [](const Source* device) { return device->lost(); })) {
    asking_ = true;
  }
  emit changed();
}

}  // namespace yggdrasil
