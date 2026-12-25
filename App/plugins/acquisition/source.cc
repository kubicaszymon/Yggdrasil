#include "plugins/acquisition/source.h"

#include <QDebug>
#include <QJsonArray>
#include <QJsonValue>

namespace yggdrasil {

Source::Source(const QJsonObject& description, const QString& address,
               QObject* parent)
    : QObject(parent),
      name_(description["name"].toString()),
      type_(description["type"].toString()),
      kind_(description["kind"].toString()),
      address_(address),
      // Agents give every device an id.
      has_agent_(description.contains("id")),
      state_(description["state"].toString()) {
  for (const QJsonValue& value : description["settings"].toArray()) {
    const QJsonObject setting = value.toObject();
    const QString kind = setting["kind"].toString();
    const bool known = kind == "one" || kind == "many";
    if (known && !setting["options"].toArray().isEmpty()) {
      settings_.append(new Setting(setting, this));
      connect(settings_.last(), &Setting::chosenChanged, this, [this] {
        refusal_.clear();
        emit changed();
      });
    } else {
      qWarning() << "Cannot show this setting of" << name_ << setting;
    }
  }
}

QString Source::state_name() const {
  // Only the agent knows when the device has stopped.
  if (working() && waiting_) return "Stopping";
  return state_.left(1).toUpper() + state_.mid(1);
}

bool Source::can_start() const {
  return has_agent_ && state_ == "ready" && !waiting_;
}

void Source::Update(const QJsonObject& description) {
  const QString state = description["state"].toString();
  if (state != state_) {
    state_ = state;
    waiting_ = false;
    refusal_.clear();
    emit changed();
  }
  // Before Start the user chooses the settings, after it only the device knows
  // them, because another computer could have started it.
  if (!working()) return;
  for (const QJsonValue& value : description["settings"].toArray()) {
    for (Setting* setting : settings_) {
      if (setting->id() == value["id"].toString()) {
        setting->set_value(value["value"]);
      }
    }
  }
}

void Source::Refuse(const QString& reason) {
  // Another computer has just started the device.
  if (!waiting_) return;
  waiting_ = false;
  refusal_ = reason;
  emit changed();
}

void Source::start() {
  if (!can_start()) return;
  QJsonObject values;
  for (const Setting* setting : settings_) {
    values.insert(setting->id(), setting->value());
  }
  waiting_ = true;
  refusal_.clear();
  emit changed();
  emit startRequested(values);
}

void Source::stop() {
  if (!can_stop()) return;
  waiting_ = true;
  emit changed();
  emit stopRequested();
}

}  // namespace yggdrasil
