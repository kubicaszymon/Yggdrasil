#ifndef YGGDRASIL_COMMON_UI_TRAY_H_
#define YGGDRASIL_COMMON_UI_TRAY_H_

#include <QIcon>
#include <QObject>
#include <QString>
#include <QSystemTrayIcon>
#include <QWindow>
#include <QtQmlIntegration>

namespace yggdrasil {

// Icon of the program next to the clock.
class Tray : public QObject {
  Q_OBJECT
  QML_ELEMENT
  // Shows a red dot on the icon
  Q_PROPERTY(bool alert READ alert WRITE set_alert NOTIFY alertChanged)

 public:
  explicit Tray(QObject* parent = nullptr);

  bool alert() const { return alert_; }
  void set_alert(bool on);

  // Shows a notification of the system.
  Q_INVOKABLE void showMessage(const QString& title, const QString& text);
  // Shows a hidden or minimized window in front of all others.
  Q_INVOKABLE static void showWindow(QWindow* window);

 signals:
  void clicked();
  void alertChanged();

 private:
  const QIcon normal_icon_;
  const QIcon alert_icon_;
  QSystemTrayIcon tray_icon_;
  bool alert_ = false;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_COMMON_UI_TRAY_H_
