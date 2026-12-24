#ifndef YGGDRASIL_CORE_CORE_SETTINGS_H_
#define YGGDRASIL_CORE_CORE_SETTINGS_H_

#include <QObject>
#include <QtQmlIntegration>

#include "core/settings_file.h"

namespace yggdrasil {

// Settings of the core itself
class CoreSettings : public QObject {
  Q_OBJECT
  QML_ELEMENT
  // The port that Yggdrasil takes at its next start
  Q_PROPERTY(int port READ port WRITE set_port NOTIFY portChanged)

 public:
  explicit CoreSettings(QObject* parent = nullptr) : QObject(parent) {}

  quint16 port() const;
  // A wrong port is ignored.
  void set_port(int port);

  // The port taken at the last start, 0 when it was not free
  quint16 last_port() const;
  void set_last_port(quint16 port);

 signals:
  void portChanged();

 private:
  SettingsFile file_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_CORE_CORE_SETTINGS_H_
