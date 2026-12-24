#include "common/ui/app_font.h"

#include <QFont>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QString>

namespace yggdrasil {

void SetAppFont() {
  const QString folder = ":/qt/qml/Yggdrasil/Ui/assets/fonts/";
  QFontDatabase::addApplicationFont(folder + "AlegreyaSans-Bold.ttf");
  QFontDatabase::addApplicationFont(folder + "AlegreyaSans-Regular.ttf");

  QFont font("Alegreya Sans");
  font.setPixelSize(17);
  QGuiApplication::setFont(font);
}

}  // namespace yggdrasil
