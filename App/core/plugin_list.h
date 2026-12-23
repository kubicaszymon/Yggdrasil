#ifndef YGGDRASIL_CORE_PLUGIN_LIST_H_
#define YGGDRASIL_CORE_PLUGIN_LIST_H_

#include <QDir>
#include <QList>
#include <QObject>
#include <QQmlListProperty>
#include <QString>
#include <QtQmlIntegration>

#include "core/plugin.h"

namespace yggdrasil {

// Plugins found at start in the folder "plugins" next to the program. Each one
// has its own subfolder there.
class PluginList : public QObject {
  Q_OBJECT
  QML_ELEMENT
  // The plugin folder as a text for the user
  Q_PROPERTY(QString folder READ folder CONSTANT)
  Q_PROPERTY(QQmlListProperty<yggdrasil::Plugin> plugins READ plugins CONSTANT)
  // Number of plugins whose process exists
  Q_PROPERTY(int aliveCount READ alive_count NOTIFY aliveCountChanged)

 public:
  explicit PluginList(QObject* parent = nullptr);

  QString folder() const { return QDir::toNativeSeparators(folder_.path()); }
  QQmlListProperty<Plugin> plugins() { return {this, &plugins_}; }
  int alive_count() const;

  // Asks all running plugins to close.
  Q_INVOKABLE void stopAll();

 signals:
  void aliveCountChanged();

 private:
  const QDir folder_;
  QList<Plugin*> plugins_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_CORE_PLUGIN_LIST_H_
