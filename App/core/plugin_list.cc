#include "core/plugin_list.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QSettings>
#include <QStringList>

namespace yggdrasil {

namespace {

enum Role { kNameRole = Qt::UserRole, kErrorRole };

// Settings of the core, on Windows in %APPDATA%\Yggdrasil\core.ini
QSettings OpenSettings() {
  return QSettings(QSettings::IniFormat, QSettings::UserScope, "Yggdrasil",
                   "core");
}

// An empty path means the default folder, next to the program.
QString FullPath(const QString& path) {
  if (path.isEmpty()) {
    return QCoreApplication::applicationDirPath() + "/plugins";
  }
  return QDir(QDir::fromNativeSeparators(path)).absolutePath();
}

// Returns what is wrong with the fields of plugin.json, empty when nothing.
QString CheckFields(const QJsonObject& json) {
  for (const char* field : {"id", "name", "version", "executable", "restart"}) {
    if (json[field].toString().isEmpty()) {
      return QString("plugin.json has no \"%1\"").arg(field);
    }
  }
  const QString restart = json["restart"].toString();
  if (restart != "auto" && restart != "manual") {
    return "\"restart\" must be auto or manual";
  }
  return {};
}

Plugin ReadPlugin(const QDir& folder) {
  Plugin plugin;
  plugin.name = folder.dirName();  // a broken plugin has only this name

  QFile file(folder.filePath("plugin.json"));
  if (!file.exists()) {
    plugin.error = "plugin.json is missing";
    return plugin;
  }
  if (!file.open(QIODevice::ReadOnly)) {
    plugin.error = "plugin.json cannot be read";
    return plugin;
  }

  const QByteArray text = file.readAll();
  QJsonParseError result;
  const QJsonObject json = QJsonDocument::fromJson(text, &result).object();
  if (result.error != QJsonParseError::NoError) {
    const auto line = text.left(result.offset).count('\n') + 1;
    plugin.error = QString("plugin.json is not valid, line %1").arg(line);
    return plugin;
  }

  plugin.error = CheckFields(json);
  if (plugin.error.isEmpty()) {
    plugin.id = json["id"].toString();
    plugin.name = json["name"].toString();
  }
  return plugin;
}

QList<Plugin> ReadPlugins(const QDir& folder) {
  QList<Plugin> plugins;
  QSet<QString> ids;
  const QStringList names = folder.entryList(QDir::Dirs | QDir::NoDotAndDotDot,
                                             QDir::Name | QDir::IgnoreCase);
  for (const QString& name : names) {
    Plugin plugin = ReadPlugin(folder.filePath(name));
    if (plugin.error.isEmpty() && ids.contains(plugin.id)) {
      plugin.name = name;
      plugin.error = QString("id \"%1\" is already used").arg(plugin.id);
    }
    ids.insert(plugin.id);
    plugins.append(plugin);
  }
  return plugins;
}

}  // namespace

PluginList::PluginList(QObject* parent)
    : QAbstractListModel(parent),
      folder_(FullPath(OpenSettings().value("pluginFolder").toString())) {
  refresh();
}

QString PluginList::folder() const { return QDir::toNativeSeparators(folder_); }

void PluginList::set_folder(const QString& path) {
  const QString folder = FullPath(path);
  if (folder != folder_) {
    folder_ = folder;
    OpenSettings().setValue("pluginFolder", path.isEmpty() ? path : folder);
    refresh();
  }
  // Always sent, so the text field shows the full path.
  emit folderChanged();
}

void PluginList::refresh() {
  beginResetModel();
  plugins_ = ReadPlugins(folder_);
  endResetModel();
  emit countChanged();
}

int PluginList::rowCount(const QModelIndex& parent) const {
  return parent.isValid() ? 0 : static_cast<int>(plugins_.size());
}

QVariant PluginList::data(const QModelIndex& index, int role) const {
  if (!index.isValid()) return {};
  const Plugin& plugin = plugins_[index.row()];
  if (role == kNameRole) return plugin.name;
  if (role == kErrorRole) return plugin.error;
  return {};
}

QHash<int, QByteArray> PluginList::roleNames() const {
  return {{kNameRole, "name"}, {kErrorRole, "error"}};
}

}  // namespace yggdrasil
