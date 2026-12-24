#include "core/log.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>

#include "core/settings_file.h"

namespace yggdrasil {

void WriteLog(const QString& text) {
  const QDir folder = QFileInfo(SettingsFile().fileName()).dir();
  folder.mkpath(".");
  QFile file(folder.filePath("core.log"));
  if (!file.open(QIODevice::Append | QIODevice::Text)) return;
  const QDateTime now = QDateTime::currentDateTime();
  file.write((now.toString("yyyy-MM-dd HH:mm:ss  ") + text + '\n').toUtf8());
}

}  // namespace yggdrasil
