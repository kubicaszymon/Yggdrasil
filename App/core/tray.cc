#include "core/tray.h"

#include <QGuiApplication>
#include <QScreen>

namespace yggdrasil {

Tray::Tray(QObject* parent)
    : QObject(parent), icon_(QGuiApplication::windowIcon()) {
  icon_.setToolTip(QGuiApplication::applicationName());
  connect(&icon_, &QSystemTrayIcon::activated, this,
          [this](QSystemTrayIcon::ActivationReason reason) {
            if (reason == QSystemTrayIcon::Trigger) emit clicked();
          });
  icon_.show();

  // The main screen changes when e.g. a monitor is connected to a laptop.
  connect(qGuiApp, &QGuiApplication::primaryScreenChanged, this,
          &Tray::UpdateFreeArea);
  UpdateFreeArea();
}

void Tray::UpdateFreeArea() {
  const QScreen* screen = QGuiApplication::primaryScreen();
  if (screen == nullptr) return;  // all monitors are disconnected

  connect(screen, &QScreen::availableGeometryChanged, this,
          &Tray::UpdateFreeArea, Qt::UniqueConnection);
  free_area_ = screen->availableGeometry();
  emit freeAreaChanged();
}

}  // namespace yggdrasil
