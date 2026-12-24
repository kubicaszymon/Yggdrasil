#ifndef YGGDRASIL_PLUGINS_ACQUISITION_SOURCE_LIST_H_
#define YGGDRASIL_PLUGINS_ACQUISITION_SOURCE_LIST_H_

#include <QAbstractListModel>
#include <QByteArray>
#include <QHash>
#include <QHostAddress>
#include <QList>
#include <QSettings>
#include <QString>
#include <QStringList>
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
  // Addresses that every search asks too, also after the next start
  Q_PROPERTY(QStringList addedAddresses READ added_addresses NOTIFY
                 addedAddressesChanged)
  // Addresses of all devices on the list
  Q_PROPERTY(QStringList connectedAddresses READ connected_addresses NOTIFY
                 connectedAddressesChanged)

 public:
  explicit SourceList(QObject* parent = nullptr);

  bool searching() const { return search_.running(); }
  int search_time() const {
    return static_cast<int>(AgentSearch::kDuration.count());
  }
  QStringList added_addresses() const;
  QStringList connected_addresses() const;

  int rowCount(const QModelIndex& parent = {}) const override;
  QVariant data(const QModelIndex& index, int role) const override;
  QHash<int, QByteArray> roleNames() const override;

  // Devices that are already on the list stay there.
  Q_INVOKABLE void search();
  // True only for a whole IPv4 address, for example 192.168.1.30
  Q_INVOKABLE static bool isAddress(const QString& text);
  // Starts a search that asks this address too. It is saved when a device
  // answers from it.
  Q_INVOKABLE void connectTo(const QString& address);
  // A device that is connected stays connected.
  Q_INVOKABLE void removeAddress(const QString& address);

 signals:
  void searchingChanged();
  void addedAddressesChanged();
  void connectedAddressesChanged();
  // The device from connectTo() is on the list.
  void connectedTo(yggdrasil::Source* source);

 private:
  void OnFound(const QString& id, const QHostAddress& address, quint16 port);
  void Add(Source* source);
  void Remove(Source* source);
  // Called after every answer and every new device.
  void CheckWanted();
  void SaveAddresses(const QStringList& addresses);

  // The file %APPDATA%\Yggdrasil\acquisition.ini
  QSettings file_{QSettings::IniFormat, QSettings::UserScope, "Yggdrasil",
                  "acquisition"};
  AgentSearch search_;
  // The address from connectTo(), until its device is on the list
  QString wanted_;
  // By the id of the agent, because it can have more than one address
  QHash<QString, AgentConnection*> agents_;
  QList<Source*> sources_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_ACQUISITION_SOURCE_LIST_H_
