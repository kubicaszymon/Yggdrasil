#include "plugins/acquisition/setting.h"

#include <QJsonArray>
#include <QJsonValue>
#include <QVariant>

namespace yggdrasil {

Setting::Setting(const QJsonObject& description, QObject* parent)
    : QObject(parent),
      name_(description["name"].toString()),
      unit_(description["unit"].toString()),
      many_(description["kind"].toString() == "many") {
  const QJsonValue value = description["value"];
  const QJsonArray chosen = many_ ? value.toArray() : QJsonArray{value};
  for (const QJsonValue& option : description["options"].toArray()) {
    // An option is a text or a number.
    options_.append(option.toVariant().toString());
    chosen_.append(chosen.contains(option));
  }
}

void Setting::click(int option) {
  if (many_) {
    chosen_[option] = !chosen_[option];
  } else {
    chosen_.fill(false);
    chosen_[option] = true;
  }
  emit chosenChanged();
}

void Setting::setAll(bool chosen) {
  chosen_.fill(chosen);
  emit chosenChanged();
}

}  // namespace yggdrasil
