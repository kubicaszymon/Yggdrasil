#include "plugins/acquisition/window_layout.h"

namespace yggdrasil {

bool WindowLayout::split() const { return file_.value("split").toBool(); }

void WindowLayout::set_split(bool on) {
  if (on == split()) return;
  file_.setValue("split", on);
  emit splitChanged();
}

}  // namespace yggdrasil
