#ifndef YGGDRASIL_PLUGINS_ACQUISITION_SOURCE_LIST_H_
#define YGGDRASIL_PLUGINS_ACQUISITION_SOURCE_LIST_H_

#include <QAbstractListModel>
#include <QByteArray>
#include <QHash>
#include <QHostAddress>
#include <QList>
#include <QString>
#include <QVariant>
#include <QtQmlIntegration>
#include <chrono>

#include "plugins/acquisition/agent_connection.h"
#include "plugins/acquisition/agent_search.h"
#include "plugins/acquisition/source.h"

namespace yggdrasil {

// Devices that were found in the network, sorted by name.
class SourceList : public QAbstractListModel {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("main() creates the list")
  Q_PROPERTY(bool searching READ searching NOTIFY searchingChanged)
  // Time of one search in milliseconds
  Q_PROPERTY(int searchTime READ search_time CONSTANT)

 public:
  explicit SourceList(QObject* parent = nullptr);

  bool searching() const { return search_.running(); }
  int search_time() const {
    return static_cast<int>(AgentSearch::kDuration.count());
  }

  int rowCount(const QModelIndex& parent = {}) const override;
  QVariant data(const QModelIndex& index, int role) const override;
  QHash<int, QByteArray> roleNames() const override;

  // Devices that are already on the list stay there.
  Q_INVOKABLE void search() { search_.Start(); }

 signals:
  void searchingChanged();

 private:
  void OnFound(const QString& id, const QHostAddress& address, quint16 port);
  void Add(Source* source);
  void Remove(Source* source);

  AgentSearch search_;
  // By the id of the agent, because it can have more than one address
  QHash<QString, AgentConnection*> agents_;
  QList<Source*> sources_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_ACQUISITION_SOURCE_LIST_H_
