#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include "common/core_connection.h"

int main(int argc, char* argv[]) {
  QGuiApplication app(argc, argv);
  const yggdrasil::CoreConnection core("example");

  QQmlApplicationEngine engine;
  engine.loadFromModule("Yggdrasil.Example", "Main");
  if (engine.rootObjects().isEmpty()) return 1;

  return app.exec();
}
