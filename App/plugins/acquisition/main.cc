#include <lsl_cpp.h>

#include <QApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QStyleHints>
#include <QVariant>
#include <QWindow>

#include "common/core_connection.h"
#include "common/ui/app_font.h"
#include "plugins/acquisition/data_server.h"
#include "plugins/acquisition/saved_sources.h"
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

  yggdrasil::CoreConnection core("acquisition");

  // 118 means 1.18
  const int lsl_version = lsl::library_version();
  qInfo("Acquisition: LSL %d.%d", lsl_version / 100, lsl_version % 100);

  yggdrasil::SourceFinder sources;
  yggdrasil::SavedSources saved(&sources);
  yggdrasil::Shutdown shutdown(sources.devices());
  QObject::connect(&core, &yggdrasil::CoreConnection::shutDownRequested, &saved,
                   &yggdrasil::SavedSources::Remove);
  QObject::connect(&core, &yggdrasil::CoreConnection::shutDownRequested,
                   &shutdown, &yggdrasil::Shutdown::Start);
  // For the shutdown of Windows. After a usual end nothing is left to stop.
  QObject::connect(&app, &QApplication::aboutToQuit, &shutdown, [&] {
    // The devices of a refused copy belong to the first one.
    if (!core.refused()) shutdown.StopAndWait();
  });
  // It says goodbye to the other plugins after the last device has stopped.
  const yggdrasil::DataServer data(&sources);
  core.set_port(data.port());

  yggdrasil::SetAppFont();

  QQmlApplicationEngine engine;
  engine.setInitialProperties({{"sources", QVariant::fromValue(&sources)},
                               {"shutdown", QVariant::fromValue(&shutdown)},
                               {"restarted", core.restarted()}});
  engine.loadFromModule("Yggdrasil.Acquisition", "Main");
  if (engine.rootObjects().isEmpty()) return 1;
  // Windows tells only real windows that it shuts down, and a window that was
  // never shown is not real yet.
  qobject_cast<QWindow*>(engine.rootObjects().constFirst())->create();

  return app.exec();
}
