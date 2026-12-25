#include <QCoreApplication>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QStyleHints>

#include "common/ui/app_font.h"
#include "tools/test_device/signal_sender.h"

int main(int argc, char* argv[]) {
  // Shows qDebug() in the console of CLion.
  qputenv("QT_FORCE_STDERR_LOGGING", "1");

  // The second copy has no window, it only sends the signal.
  if (argc > 1 && qstrcmp(argv[1], yggdrasil::kSendSignal) == 0) {
    const QCoreApplication app(argc, argv);
    return yggdrasil::SendSignal(app.arguments());
  }

  QGuiApplication app(argc, argv);
  // The title bar is dark like the window, also when Windows is light.
  app.styleHints()->setColorScheme(Qt::ColorScheme::Dark);
  yggdrasil::SetAppFont();

  QQmlApplicationEngine engine;
  engine.loadFromModule("Yggdrasil.TestDevice", "Main");
  if (engine.rootObjects().isEmpty()) return 1;

  return app.exec();
}
