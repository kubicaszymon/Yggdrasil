#include "plugins/acquisition/source.h"

namespace yggdrasil {

Source::Source(const QJsonObject& description, const QString& address,
               QObject* parent)
    : QObject(parent),
      name_(description["name"].toString()),
      type_(description["type"].toString()),
      kind_(description["kind"].toString()),
      address_(address),
      state_(description["state"].toString()) {}

void Source::set_state(const QString& state) {
  if (state == state_) return;
  state_ = state;
  emit stateChanged();
}

}  // namespace yggdrasil
