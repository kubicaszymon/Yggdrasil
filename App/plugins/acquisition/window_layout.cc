#include "plugins/acquisition/window_layout.h"

namespace yggdrasil {

bool WindowLayout::split() const { return file_.value("split").toBool(); }

void WindowLayout::set_split(bool on) {
  if (on == split()) return;
  file_.setValue("split", on);
  emit splitChanged();
}

bool WindowLayout::hidden() const { return file_.value("hidden").toBool(); }

void WindowLayout::set_hidden(bool on) {
  if (on == hidden()) return;
  file_.setValue("hidden", on);
  emit hiddenChanged();
}

}  // namespace yggdrasil
