#ifndef YGGDRASIL_PLUGINS_ACQUISITION_SOURCE_FINDER_H_
#define YGGDRASIL_PLUGINS_ACQUISITION_SOURCE_FINDER_H_

#include <QElapsedTimer>
#include <QHash>
#include <QHostAddress>
#include <QJsonArray>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QtQmlIntegration>
#include <chrono>

#include "plugins/acquisition/agent_connection.h"
#include "plugins/acquisition/lsl_messages.h"
#include "plugins/acquisition/lsl_stream.h"
#include "plugins/acquisition/network_search.h"
#include "plugins/acquisition/settings_file.h"
#include "plugins/acquisition/source.h"
#include "plugins/acquisition/source_list.h"

namespace yggdrasil {

// Finds devices and LSL streams in the network and keeps contact with them.
class SourceFinder : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("main() creates the finder")
  Q_PROPERTY(yggdrasil::SourceList* devices READ devices CONSTANT)
  // LSL streams of programs without an agent
  Q_PROPERTY(yggdrasil::SourceList* streams READ streams CONSTANT)
  Q_PROPERTY(bool searching READ searching NOTIFY searchingChanged)
  // Time of one search in milliseconds
  Q_PROPERTY(int searchTime READ search_time CONSTANT)
  // Addresses that every search asks too, also after the next start
  Q_PROPERTY(QStringList addedAddresses READ added_addresses NOTIFY
                 addedAddressesChanged)
  // A device that was started here and comes back is started again by itself.
  // Saved for the next start too.
  Q_PROPERTY(bool startLostDevices READ start_lost_devices WRITE
                 set_start_lost_devices NOTIFY startLostDevicesChanged)
  // Addresses of everything on both lists that is not lost
  Q_PROPERTY(QStringList connectedAddresses READ connected_addresses NOTIFY
                 connectedAddressesChanged)
  // The user should look at the window, because a source is lost or has a
  // warning.
  Q_PROPERTY(bool alert READ alert NOTIFY alertChanged)

 public:
  explicit SourceFinder(QObject* parent = nullptr);

  SourceList* devices() { return &devices_; }
  SourceList* streams() { return &streams_; }
  bool searching() const { return search_.running(); }
  int search_time() const {
    return static_cast<int>(NetworkSearch::kDuration.count());
  }
  QStringList added_addresses() const;
  bool start_lost_devices() const;
  void set_start_lost_devices(bool on);
  QStringList connected_addresses() const;
  bool alert() const;

  // The sources in use, for the return after a crash of the plugin. After
  // Restore() they are lost until they answer.
  QJsonArray Save() const;
  void Restore(const QJsonArray& sources);

  // Everything that is already on the lists stays there.
  Q_INVOKABLE void search();
  // True only for a whole IPv4 address, for example 192.168.1.30
  Q_INVOKABLE static bool isAddress(const QString& text);
  // Starts a search that asks this address too. It is saved when something
  // from it is on a list.
  Q_INVOKABLE void connectTo(const QString& address);
  // What is connected stays connected.
  Q_INVOKABLE void removeAddress(const QString& address);

 signals:
  // Something on the lists is different, for example the time of streaming
  void changed();
  void searchingChanged();
  void addedAddressesChanged();
  void startLostDevicesChanged();
  void connectedAddressesChanged();
  void alertChanged();
  // The device or the stream from connectTo() is on a list.
  void connectedTo(yggdrasil::Source* source);

 private:
  void OnAgentFound(const QString& id, const QHostAddress& address,
                    quint16 port);
  // Without "add" a new stream waits for Refresh.
  void OnStreamFound(const LslAnswer& answer, const QHostAddress& address,
                     bool add);
  // Gives the stream its old row or a new one. The streams on the list that
  // look the same were asked at this time.
  void UpdateStreams(const LslAnswer& answer, const QHostAddress& address,
                     bool add, const QElapsedTimer& time);
  AgentConnection* MakeAgent(const QString& id);
  LslStream* MakeStream(const LslAnswer& answer, const QHostAddress& address);
  // Returns null when the stream is not on the list.
  LslStream* FindStream(const QString& uid) const;
  // Asks again and again as long as there is no contact with something.
  void SearchLost();
  void AddDevice(Source* device);
  // The stream of a device does not stand on the second list.
  bool IsDeviceStream(const QString& source_id) const;
  // The search can find a stream before its device says that it streams.
  void RemoveDeviceStreams();
  void RemoveStream(LslStream* stream);
  void OnSearchingChanged();
  void AddAddress(const QObject* program, const QHostAddress& address);
  // Everything on both lists
  QList<Source*> Sources() const;
  // Called after every answer and every change of the lists and the sources.
  void OnChange();
  void CheckWanted();
  // Returns null when nothing on the list has the wanted address.
  Source* FindWanted(const SourceList& list) const;
  void SaveAddresses(const QStringList& addresses);

  SettingsFile file_;
  NetworkSearch search_;
  NetworkSearch lost_search_;
  // The address from connectTo(), until something from it is on a list
  QString wanted_;
  // By the id of the agent, because it can have more than one address
  QHash<QString, AgentConnection*> agents_;
  QList<LslStream*> lsl_streams_;
  // All addresses from which an agent or a stream has answered. The key is the
  // parent of its sources.
  QHash<const QObject*, QStringList> addresses_;
  SourceList devices_;
  SourceList streams_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_ACQUISITION_SOURCE_FINDER_H_
