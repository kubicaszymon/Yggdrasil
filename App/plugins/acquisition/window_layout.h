#ifndef YGGDRASIL_PLUGINS_ACQUISITION_WINDOW_LAYOUT_H_
#define YGGDRASIL_PLUGINS_ACQUISITION_WINDOW_LAYOUT_H_

#include <QObject>
#include <QtQmlIntegration>

#include "plugins/acquisition/settings_file.h"

namespace yggdrasil {

// How the user has arranged the windows, also after the next start
class WindowLayout : public QObject {
  Q_OBJECT
  QML_ELEMENT
  // True when the settings of a source are in their own window
  Q_PROPERTY(bool split READ split WRITE set_split NOTIFY splitChanged)

 public:
  explicit WindowLayout(QObject* parent = nullptr) : QObject(parent) {}

  bool split() const;
  void set_split(bool on);

 signals:
  void splitChanged();

 private:
  SettingsFile file_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_ACQUISITION_WINDOW_LAYOUT_H_
