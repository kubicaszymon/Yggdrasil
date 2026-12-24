#ifndef YGGDRASIL_CORE_PLUGIN_OPTIONS_H_
#define YGGDRASIL_CORE_PLUGIN_OPTIONS_H_

#include <QObject>
#include <QString>
#include <QVariant>
#include <QtQmlIntegration>

#include "core/settings_file.h"

namespace yggdrasil {

// What the core does when a plugin fails. Every plugin has its own section in
// core.ini.
class PluginOptions : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Plugin creates its options")
  // Start the plugin again after a crash
  Q_PROPERTY(bool restartCrashed READ restart_crashed WRITE set_restart_crashed
                 NOTIFY changed)
  // How many times in a row, 0 means without a limit
  Q_PROPERTY(
      int maxRestarts READ max_restarts WRITE set_max_restarts NOTIFY changed)
  // End the plugin by force and start it again when it does not respond
  Q_PROPERTY(bool restartSilent READ restart_silent WRITE set_restart_silent
                 NOTIFY changed)
  // After how many seconds without a sign of life
  Q_PROPERTY(
      int maxSilence READ max_silence WRITE set_max_silence NOTIFY changed)

 public:
  // The second argument is used until the user chooses something else.
  PluginOptions(const QString& id, bool restart_crashed, QObject* parent);

  bool restart_crashed() const;
  void set_restart_crashed(bool on);
  int max_restarts() const;
  void set_max_restarts(int count);
  bool restart_silent() const;
  void set_restart_silent(bool on);
  int max_silence() const;
  // Less than 10 seconds is ignored.
  void set_max_silence(int seconds);

 signals:
  void changed();

 private:
  void Save(const char* key, const QVariant& value);

  const bool default_restart_crashed_;
  SettingsFile file_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_CORE_PLUGIN_OPTIONS_H_
