#ifndef YGGDRASIL_CORE_TRAY_H_
#define YGGDRASIL_CORE_TRAY_H_

#include <QObject>
#include <QRect>
#include <QSystemTrayIcon>
#include <QtQmlIntegration>

namespace yggdrasil {

// Our icon next to the clock and the screen area above the taskbar.
class Tray : public QObject {
  Q_OBJECT
  QML_ELEMENT
  // Main screen without the taskbar
  Q_PROPERTY(QRect freeArea READ free_area NOTIFY freeAreaChanged)

 public:
  explicit Tray(QObject* parent = nullptr);

  QRect free_area() const { return free_area_; }

 signals:
  void clicked();
  void freeAreaChanged();

 private:
  void UpdateFreeArea();

  QSystemTrayIcon icon_;
  QRect free_area_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_CORE_TRAY_H_
