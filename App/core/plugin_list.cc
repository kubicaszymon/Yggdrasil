#include "core/plugin_list.h"

#include <QCoreApplication>
#include <QSet>
#include <QStringList>
#include <algorithm>
#include <utility>

namespace yggdrasil {

PluginList::PluginList(QObject* parent)
    : QObject(parent),
      folder_(QCoreApplication::applicationDirPath() + "/plugins") {
  QSet<QString> ids;
  const QStringList names = folder_.entryList(QDir::Dirs | QDir::NoDotAndDotDot,
                                              QDir::Name | QDir::IgnoreCase);
  for (const QString& name : names) {
    auto* plugin = new Plugin(folder_.filePath(name), this);
    const QString id = plugin->id();
    if (ids.contains(id)) {
      plugin->SetBroken(QString("id \"%1\" is already used").arg(id));
    }
    if (!id.isEmpty()) ids.insert(id);
    connect(plugin, &Plugin::statusChanged, this,
            &PluginList::aliveCountChanged);
    plugins_.append(plugin);
  }
}

int PluginList::alive_count() const {
  return static_cast<int>(
      std::count_if(plugins_.begin(), plugins_.end(),
                    [](const Plugin* plugin) { return plugin->alive(); }));
}

void PluginList::stopAll() {
  for (Plugin* plugin : std::as_const(plugins_)) plugin->stop();
}

}  // namespace yggdrasil
