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
      state_(description["state"].toString()) {
  for (const QJsonValue& value : description["settings"].toArray()) {
    const QJsonObject setting = value.toObject();
    const QString kind = setting["kind"].toString();
    const bool known = kind == "one" || kind == "many";
    if (known && !setting["options"].toArray().isEmpty()) {
      settings_.append(new Setting(setting, this));
    } else {
      qWarning() << "Cannot show this setting of" << name_ << setting;
    }
  }
}

void Source::set_state(const QString& state) {
  if (state == state_) return;
  state_ = state;
  emit stateChanged();
}

}  // namespace yggdrasil
