#ifndef YGGDRASIL_PLUGINS_VIEWER_WINDOW_PLACE_H_
#define YGGDRASIL_PLUGINS_VIEWER_WINDOW_PLACE_H_

#include <QObject>
#include <QSettings>
#include <QTimer>
#include <QWindow>

namespace yggdrasil {

// Remembers where the window was and how big, also after a crash.
class WindowPlace : public QObject {
  Q_OBJECT

 public:
  explicit WindowPlace(QWindow* window, QObject* parent = nullptr);

  // Shows the window where it was the last time.
  void ShowWindow();

 private:
  void Save();

  QWindow* const window_;
  // The file %APPDATA%\Yggdrasil\viewer.ini
  QSettings file_;
  QTimer timer_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_VIEWER_WINDOW_PLACE_H_
