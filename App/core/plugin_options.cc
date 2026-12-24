#include "core/plugin_options.h"

#include <algorithm>

namespace yggdrasil {

namespace {

constexpr int kMinSilence = 10;

}  // namespace

PluginOptions::PluginOptions(const QString& id, bool restart_crashed,
                             QObject* parent)
    : QObject(parent), default_restart_crashed_(restart_crashed) {
  file_.beginGroup(id);
}

bool PluginOptions::restart_crashed() const {
  return file_.value("restartCrashed", default_restart_crashed_).toBool();
}

void PluginOptions::set_restart_crashed(bool on) { Save("restartCrashed", on); }

int PluginOptions::max_restarts() const {
  return std::max(file_.value("maxRestarts").toInt(), 0);
}

void PluginOptions::set_max_restarts(int count) {
  if (count >= 0 && count != max_restarts()) Save("maxRestarts", count);
}

bool PluginOptions::restart_silent() const {
  return file_.value("restartSilent").toBool();
}

void PluginOptions::set_restart_silent(bool on) { Save("restartSilent", on); }

int PluginOptions::max_silence() const {
  const int seconds = file_.value("maxSilence").toInt();
  return seconds >= kMinSilence ? seconds : 60;
}

void PluginOptions::set_max_silence(int seconds) {
  if (seconds >= kMinSilence && seconds != max_silence()) {
    Save("maxSilence", seconds);
  }
}

void PluginOptions::Save(const char* key, const QVariant& value) {
  file_.setValue(key, value);
  emit changed();
}

}  // namespace yggdrasil
