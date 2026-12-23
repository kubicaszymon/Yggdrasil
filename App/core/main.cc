#include <QApplication>
#include <QFont>
#include <QFontDatabase>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QString>

namespace {

// Path of a file built into the program.
QString Asset(const QString& name) {
  return ":/qt/qml/Yggdrasil/Core/assets/" + name;
}

}  // namespace

int main(int argc, char* argv[]) {
  // The tray icon needs QApplication, QGuiApplication is not enough.
  QApplication app(argc, argv);
  app.setApplicationName("Yggdrasil");
  app.setWindowIcon(QIcon(Asset("yggdrasil.ico")));
  // Hiding the window must not close the program, it stays in the tray.
  app.setQuitOnLastWindowClosed(false);

  QFontDatabase::addApplicationFont(Asset("fonts/Grenze-Bold.ttf"));
  QFontDatabase::addApplicationFont(Asset("fonts/AlegreyaSans-Bold.ttf"));
  QFontDatabase::addApplicationFont(Asset("fonts/AlegreyaSans-Regular.ttf"));
  QFont font("Alegreya Sans");
  font.setPixelSize(17);
  app.setFont(font);

  QQmlApplicationEngine engine;
  engine.loadFromModule("Yggdrasil.Core", "Main");
  if (engine.rootObjects().isEmpty()) return 1;

  return app.exec();
}
