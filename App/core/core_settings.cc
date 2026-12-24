#include "core/core_settings.h"

#include "common/messages.h"

namespace yggdrasil {

namespace {

// Lower ports are for the system.
bool IsPort(int number) { return number >= 1024 && number <= 65535; }

}  // namespace

quint16 CoreSettings::port() const {
  const int port = file_.value("port").toInt();
  return IsPort(port) ? static_cast<quint16>(port) : kDefaultPort;
}

void CoreSettings::set_port(int port) {
  if (!IsPort(port) || port == this->port()) return;
  file_.setValue("port", port);
  emit portChanged();
}

quint16 CoreSettings::last_port() const {
  return file_.value("lastPort").toString().toUShort();
}

void CoreSettings::set_last_port(quint16 port) {
  file_.setValue("lastPort", port);
}

}  // namespace yggdrasil
