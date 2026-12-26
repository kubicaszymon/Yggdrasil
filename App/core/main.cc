#include <QApplication>
#include <QFontDatabase>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QString>
#include <QVariant>

#include "common/ui/app_font.h"
#include "core/core_settings.h"
#include "core/plugin_list.h"
#include "core/plugin_server.h"

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace {

// Path of a file built into the program.
QString Asset(const QString& name) {
  return ":/qt/qml/Yggdrasil/Core/assets/" + name;
}

}  // namespace

int main(int argc, char* argv[]) {
  // Shows qDebug() in the console of CLion.
  qputenv("QT_FORCE_STDERR_LOGGING", "1");
#ifdef Q_OS_WIN
  // Windows shuts down programs with a higher level first. The plugins have the
  // usual 0x280, they need time and would end together with the core.
  SetProcessShutdownParameters(0x27F, 0);
#endif

  // The tray icon needs QApplication, QGuiApplication is not enough.
  QApplication app(argc, argv);
  app.setApplicationName("Yggdrasil");
  app.setWindowIcon(QIcon(Asset("yggdrasil.ico")));
  // Hiding the window must not close the program, it stays in the tray.
  app.setQuitOnLastWindowClosed(false);

  yggdrasil::CoreSettings settings;
  const quint16 port = settings.port();
  const quint16 last_port = settings.last_port();
  // The port could have been changed while the first Yggdrasil still runs.
  if (last_port != 0 && last_port != port &&
      yggdrasil::PluginServer::ShowOther(last_port)) {
    return 0;
  }
  yggdrasil::PluginList plugins(port);
  yggdrasil::PluginServer server(port, &plugins);
  const bool port_free = server.error().isEmpty();
  if (!port_free && yggdrasil::PluginServer::ShowOther(port)) return 0;
  settings.set_last_port(port_free ? port : 0);

  yggdrasil::SetAppFont();
  // Only the name Yggdrasil has its own font.
  QFontDatabase::addApplicationFont(Asset("fonts/Grenze-Bold.ttf"));

  QQmlApplicationEngine engine;
  engine.setInitialProperties({{"pluginList", QVariant::fromValue(&plugins)},
                               {"server", QVariant::fromValue(&server)}});
  engine.loadFromModule("Yggdrasil.Core", "Main");
  if (engine.rootObjects().isEmpty()) return 1;

  return app.exec();
}
