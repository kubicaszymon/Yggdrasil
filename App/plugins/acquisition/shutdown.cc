#include "plugins/acquisition/shutdown.h"

#include <QCoreApplication>
#include <QEventLoop>
#include <algorithm>
#include <chrono>

namespace yggdrasil {
namespace {

// A device that does not stop in this time does not answer.
constexpr std::chrono::seconds kAnswerLimit(5);

// Windows ends a program that needs more than 5 s for its end.
constexpr std::chrono::seconds kWindowsLimit(3);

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

void Shutdown::StopAndWait() {
  // The question was shown, so there was enough time for the answers.
  if (asking_) return;
  running_ = true;
  // Check() would show the question.
  for (const Source* device : devices_->sources()) device->disconnect(this);
  StopDevices();
  emit changed();
  QEventLoop loop;
  QTimer::singleShot(kWindowsLimit, &loop, &QEventLoop::quit);
  for (const Source* device : StartedHere()) {
    connect(device, &Source::changed, &loop, [this, &loop] {
      if (AllLost()) loop.quit();
    });
  }
  if (!AllLost()) loop.exec();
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

bool Shutdown::AllLost() const {
  const QList<Source*> devices = StartedHere();
  return std::all_of(devices.begin(), devices.end(),
                     [](const Source* device) { return device->lost(); });
}

void Shutdown::Check() {
  if (StartedHere().isEmpty()) {
    // Unlike quit(), no window can refuse it.
    QCoreApplication::exit(0);
    return;
  }
  if (AllLost()) asking_ = true;
  emit changed();
}

}  // namespace yggdrasil
