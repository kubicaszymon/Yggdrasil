#ifndef YGGDRASIL_PLUGINS_ACQUISITION_SETTINGS_FILE_H_
#define YGGDRASIL_PLUGINS_ACQUISITION_SETTINGS_FILE_H_

#include <QSettings>

namespace yggdrasil {

// The file %APPDATA%\Yggdrasil\acquisition.ini
class SettingsFile : public QSettings {
 public:
  SettingsFile()
      : QSettings(IniFormat, UserScope, "Yggdrasil", "acquisition") {}
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_ACQUISITION_SETTINGS_FILE_H_
