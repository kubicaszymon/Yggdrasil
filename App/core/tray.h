#ifndef YGGDRASIL_CORE_TRAY_H_
#define YGGDRASIL_CORE_TRAY_H_

#include <QIcon>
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
  // Shows a red dot on the icon
  Q_PROPERTY(bool alert READ alert WRITE set_alert NOTIFY alertChanged)

 public:
  explicit Tray(QObject* parent = nullptr);

  QRect free_area() const { return free_area_; }

  bool alert() const { return alert_; }
  void set_alert(bool on);

 signals:
  void clicked();
  void freeAreaChanged();
  void alertChanged();

 private:
  void UpdateFreeArea();

  const QIcon normal_icon_;
  const QIcon alert_icon_;
  QSystemTrayIcon tray_icon_;
  bool alert_ = false;
  QRect free_area_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_CORE_TRAY_H_
