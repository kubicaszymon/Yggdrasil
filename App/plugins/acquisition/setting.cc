#include "plugins/acquisition/setting.h"

#include <QJsonArray>
#include <QJsonValue>
#include <QVariant>
#include <optional>

#include "plugins/acquisition/electrode_places.h"

namespace yggdrasil {

Setting::Setting(const QJsonObject& description, QObject* parent)
    : QObject(parent),
      name_(description["name"].toString()),
      unit_(description["unit"].toString()),
      many_(description["kind"].toString() == "many") {
  const QJsonValue value = description["value"];
  const QJsonArray chosen = many_ ? value.toArray() : QJsonArray{value};
  // Only the device knows if its names follow the 10-20 system.
  const bool standard_names = description["labelscheme"].toString() == "10-20";
  for (const QJsonValue& option : description["options"].toArray()) {
    // An option is a text or a number.
    const QString name = option.toVariant().toString();
    const std::optional<QPointF> place =
        standard_names ? PlaceOfElectrode(name) : std::nullopt;
    options_.append(name);
    places_.append(place ? QVariant(*place) : QVariant());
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
