#ifndef YGGDRASIL_CORE_SETTINGS_FILE_H_
#define YGGDRASIL_CORE_SETTINGS_FILE_H_

#include <QSettings>

namespace yggdrasil {

// The file %APPDATA%\Yggdrasil\core.ini
class SettingsFile : public QSettings {
 public:
  SettingsFile() : QSettings(IniFormat, UserScope, "Yggdrasil", "core") {}
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_CORE_SETTINGS_FILE_H_
