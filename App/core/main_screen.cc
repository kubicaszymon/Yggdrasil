#include "core/main_screen.h"

#include <QGuiApplication>
#include <QScreen>

namespace yggdrasil {

MainScreen::MainScreen(QObject* parent) : QObject(parent) {
  // The main screen changes when e.g. a monitor is connected to a laptop.
  connect(qGuiApp, &QGuiApplication::primaryScreenChanged, this,
          &MainScreen::UpdateFreeArea);
  UpdateFreeArea();
}

void MainScreen::UpdateFreeArea() {
  const QScreen* screen = QGuiApplication::primaryScreen();
  if (screen == nullptr) return;  // all monitors are disconnected

  connect(screen, &QScreen::availableGeometryChanged, this,
          &MainScreen::UpdateFreeArea, Qt::UniqueConnection);
  free_area_ = screen->availableGeometry();
  emit freeAreaChanged();
}

}  // namespace yggdrasil
