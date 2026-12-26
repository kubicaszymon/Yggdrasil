#include "plugins/acquisition/setting.h"

#include <QVariant>
#include <optional>

#include "plugins/acquisition/electrode_places.h"

namespace yggdrasil {

Setting::Setting(const QJsonObject& description, QObject* parent)
    : QObject(parent),
      id_(description["id"].toString()),
      name_(description["name"].toString()),
      unit_(description["unit"].toString()),
      many_(description["kind"].toString() == "many"),
      raw_options_(description["options"].toArray()) {
  // Only the device knows if its names follow the 10-20 system.
  const bool standard_names = description["labelscheme"].toString() == "10-20";
  for (const QJsonValue& option : raw_options_) {
    const QString name = option.toVariant().toString();
    const std::optional<QPointF> place =
        standard_names ? PlaceOfElectrode(name) : std::nullopt;
    options_.append(name);
    places_.append(place ? QVariant(*place) : QVariant());
  }
  set_value(description["value"]);
}

void Setting::set_value(const QJsonValue& value) {
  const QJsonArray wanted = many_ ? value.toArray() : QJsonArray{value};
  QList<bool> chosen;
  for (const QJsonValue& option : raw_options_) {
    chosen.append(wanted.contains(option));
  }
  if (chosen == chosen_) return;
  chosen_ = chosen;
  emit chosenChanged();
}

void Setting::Expect() {
  expected_ = chosen_;
  emit expectedChanged();
}

QJsonValue Setting::expected_value() const {
  QJsonArray options;
  for (qsizetype i = 0; i < expected_.size(); ++i) {
    if (expected_[i]) options.append(raw_options_[i]);
  }
  return many_ ? QJsonValue(options) : options.at(0);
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
