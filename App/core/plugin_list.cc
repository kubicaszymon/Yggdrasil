#include "core/plugin_list.h"

#include <QCoreApplication>
#include <QSet>
#include <QStringList>
#include <algorithm>
#include <utility>

namespace yggdrasil {

PluginList::PluginList(quint16 core_port, QObject* parent)
    : QObject(parent),
      folder_(QCoreApplication::applicationDirPath() + "/plugins") {
  QSet<QString> ids;
  const QStringList names = folder_.entryList(QDir::Dirs | QDir::NoDotAndDotDot,
                                              QDir::Name | QDir::IgnoreCase);
  for (const QString& name : names) {
    auto* plugin = new Plugin(folder_.filePath(name), core_port, this);
    const QString id = plugin->id();
    if (ids.contains(id)) {
      plugin->SetBroken(QString("id \"%1\" is already used").arg(id));
    }
    if (!id.isEmpty()) ids.insert(id);
    connect(plugin, &Plugin::statusChanged, this, &PluginList::changed);
    connect(plugin, &Plugin::portRequested, this,
            [this, plugin](const QString& wanted) {
              const Plugin* other = Find(wanted);
              plugin->SendPort(wanted, other == nullptr ? 0 : other->port());
            });
    plugins_.append(plugin);
  }
}

int PluginList::alive_count() const {
  return static_cast<int>(
      std::count_if(plugins_.begin(), plugins_.end(),
                    [](const Plugin* plugin) { return plugin->alive(); }));
}

bool PluginList::trouble() const {
  return std::any_of(plugins_.begin(), plugins_.end(),
                     [](const Plugin* plugin) { return plugin->failed(); });
}

Plugin* PluginList::Find(const QString& id) const {
  for (Plugin* plugin : plugins_) {
    if (plugin->id() == id && plugin->status() != Plugin::Broken) return plugin;
  }
  return nullptr;
}

void PluginList::stopAll() {
  for (Plugin* plugin : std::as_const(plugins_)) plugin->stop();
}

}  // namespace yggdrasil
