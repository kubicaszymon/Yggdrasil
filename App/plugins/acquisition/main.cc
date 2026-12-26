#include <lsl_cpp.h>

#include <QApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QStyleHints>
#include <QVariant>

#include "common/core_connection.h"
#include "common/ui/app_font.h"
#include "plugins/acquisition/shutdown.h"
#include "plugins/acquisition/source_finder.h"

int main(int argc, char* argv[]) {
  // The tray icon needs QApplication, QGuiApplication is not enough.
  QApplication app(argc, argv);
  app.setApplicationName("Acquisition");
  app.setWindowIcon(
      QIcon(":/qt/qml/Yggdrasil/Acquisition/assets/acquisition.ico"));
  // Hiding the window must not close the program, it stays in the tray.
  app.setQuitOnLastWindowClosed(false);
  // The title bar is dark like the window, also when Windows is light.
  app.styleHints()->setColorScheme(Qt::ColorScheme::Dark);

  const yggdrasil::CoreConnection core("acquisition");

  // 118 means 1.18
  const int lsl_version = lsl::library_version();
  qInfo("Acquisition: LSL %d.%d", lsl_version / 100, lsl_version % 100);

  yggdrasil::SourceFinder sources;
  yggdrasil::Shutdown shutdown(sources.devices());
  QObject::connect(&core, &yggdrasil::CoreConnection::shutDownRequested,
                   &shutdown, &yggdrasil::Shutdown::Start);

  yggdrasil::SetAppFont();

  QQmlApplicationEngine engine;
  engine.setInitialProperties({{"sources", QVariant::fromValue(&sources)},
                               {"shutdown", QVariant::fromValue(&shutdown)}});
  engine.loadFromModule("Yggdrasil.Acquisition", "Main");
  if (engine.rootObjects().isEmpty()) return 1;

  return app.exec();
}
