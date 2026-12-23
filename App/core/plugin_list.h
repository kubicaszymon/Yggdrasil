#ifndef YGGDRASIL_CORE_PLUGIN_LIST_H_
#define YGGDRASIL_CORE_PLUGIN_LIST_H_

#include <QAbstractListModel>
#include <QList>
#include <QString>
#include <QUrl>
#include <QtQmlIntegration>

namespace yggdrasil {

struct Plugin {
  QString id;
  QString name;
  // Short reason why the plugin is broken, empty when it is fine
  QString error;
};

// Plugins found in the plugin folder, each one has its own subfolder there.
class PluginList : public QAbstractListModel {
  Q_OBJECT
  QML_ELEMENT
  // The plugin folder as a text for the user
  Q_PROPERTY(QString folder READ folder WRITE set_folder NOTIFY folderChanged)
  // The same folder as a URL, the folder dialog needs it
  Q_PROPERTY(
      QUrl folderUrl READ folder_url WRITE set_folder_url NOTIFY folderChanged)
  Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

 public:
  explicit PluginList(QObject* parent = nullptr);

  QString folder() const;
  // An empty path brings back the default folder.
  void set_folder(const QString& path);

  QUrl folder_url() const { return QUrl::fromLocalFile(folder_); }
  void set_folder_url(const QUrl& url) { set_folder(url.toLocalFile()); }

  // Reads the plugin folder again.
  Q_INVOKABLE void refresh();

  int rowCount(const QModelIndex& parent = {}) const override;
  QVariant data(const QModelIndex& index, int role) const override;
  QHash<int, QByteArray> roleNames() const override;

 signals:
  void folderChanged();
  void countChanged();

 private:
  QString folder_;
  QList<Plugin> plugins_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_CORE_PLUGIN_LIST_H_
