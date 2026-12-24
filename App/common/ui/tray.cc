#include "common/ui/tray.h"

#include <QColor>
#include <QGuiApplication>
#include <QList>
#include <QPainter>
#include <QPixmap>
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
}

void Tray::set_alert(bool on) {
  if (alert_ == on) return;
  alert_ = on;
  tray_icon_.setIcon(on ? alert_icon_ : normal_icon_);
  emit alertChanged();
}

void Tray::showMessage(const QString& title, const QString& text) {
  tray_icon_.showMessage(title, text, normal_icon_);
}

void Tray::showWindow(QWindow* window) {
  // A maximized window stays maximized, QWindow::show() would shrink it.
  window->setWindowStates(window->windowStates() & ~Qt::WindowMinimized);
  window->setVisible(true);
  window->raise();
  window->requestActivate();
}

}  // namespace yggdrasil
