#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QStyleHints>
#include <QWindow>

#include "common/core_connection.h"
#include "common/ui/app_font.h"
#include "plugins/viewer/window_place.h"

int main(int argc, char* argv[]) {
  QGuiApplication app(argc, argv);
  app.setApplicationName("Display");
  app.setWindowIcon(QIcon(":/qt/qml/Yggdrasil/Viewer/assets/display.ico"));
  // The title bar is dark like the window, also when Windows is light.
  app.styleHints()->setColorScheme(Qt::ColorScheme::Dark);

  const yggdrasil::CoreConnection core("viewer");

  yggdrasil::SetAppFont();

  QQmlApplicationEngine engine;
  engine.loadFromModule("Yggdrasil.Viewer", "Main");
  if (engine.rootObjects().isEmpty()) return 1;

  yggdrasil::WindowPlace place(
      qobject_cast<QWindow*>(engine.rootObjects().constFirst()));
  place.ShowWindow();

  return app.exec();
}
