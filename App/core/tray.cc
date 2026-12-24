#include "core/tray.h"

#include <QColor>
#include <QGuiApplication>
#include <QList>
#include <QPainter>
#include <QPixmap>
#include <QScreen>
#include <QSize>

namespace yggdrasil {

namespace {

// Draws a red dot in the top right corner of the icon, in every size.
QIcon WithDot(const QIcon& icon) {
  QIcon result;
  const QList<QSize> sizes = icon.availableSizes();
  for (const QSize& size : sizes) {
    QPixmap pixmap = icon.pixmap(size, 1.0);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    // Visible on a dark and on a light taskbar
    painter.setBrush(QColor("#E5482D"));
    const int width = size.width() / 2;
    painter.drawEllipse(width, 0, width, width);
    painter.end();
    result.addPixmap(pixmap);
  }
  return result;
}

}  // namespace

Tray::Tray(QObject* parent)
    : QObject(parent),
      normal_icon_(QGuiApplication::windowIcon()),
      alert_icon_(WithDot(normal_icon_)),
      tray_icon_(normal_icon_) {
  tray_icon_.setToolTip(QGuiApplication::applicationName());
  connect(&tray_icon_, &QSystemTrayIcon::activated, this,
          [this](QSystemTrayIcon::ActivationReason reason) {
            if (reason == QSystemTrayIcon::Trigger) emit clicked();
          });
  tray_icon_.show();

  // The main screen changes when e.g. a monitor is connected to a laptop.
  connect(qGuiApp, &QGuiApplication::primaryScreenChanged, this,
          &Tray::UpdateFreeArea);
  UpdateFreeArea();
}

void Tray::set_alert(bool on) {
  if (alert_ == on) return;
  alert_ = on;
  tray_icon_.setIcon(on ? alert_icon_ : normal_icon_);
  emit alertChanged();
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
