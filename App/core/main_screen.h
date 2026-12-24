#ifndef YGGDRASIL_CORE_MAIN_SCREEN_H_
#define YGGDRASIL_CORE_MAIN_SCREEN_H_

#include <QObject>
#include <QRect>
#include <QtQmlIntegration>

namespace yggdrasil {

// Tells QML where the taskbar is.
class MainScreen : public QObject {
  Q_OBJECT
  QML_ELEMENT
  // Main screen without the taskbar
  Q_PROPERTY(QRect freeArea READ free_area NOTIFY freeAreaChanged)

 public:
  explicit MainScreen(QObject* parent = nullptr);

  QRect free_area() const { return free_area_; }

 signals:
  void freeAreaChanged();

 private:
  void UpdateFreeArea();

  QRect free_area_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_CORE_MAIN_SCREEN_H_
