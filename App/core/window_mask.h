#ifndef YGGDRASIL_CORE_WINDOW_MASK_H_
#define YGGDRASIL_CORE_WINDOW_MASK_H_

#include <QObject>
#include <QRect>
#include <QWindow>
#include <QtQmlIntegration>

namespace yggdrasil {

// Gives QML the function QWindow::setMask(), which is missing there.
class WindowMask : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_SINGLETON

 public:
  // Only this area of the window is shown and takes clicks. Other clicks go to
  // the program behind.
  Q_INVOKABLE static void set(QWindow* window, const QRect& area) {
    window->setMask(area);
  }
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_CORE_WINDOW_MASK_H_
