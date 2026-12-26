#include "plugins/acquisition/source_finder.h"

#include <algorithm>

namespace yggdrasil {

SourceFinder::SourceFinder(QObject* parent) : QObject(parent) {
  connect(&search_, &NetworkSearch::agentFound, this,
          &SourceFinder::OnAgentFound);
  connect(&search_, &NetworkSearch::streamFound, this,
          &SourceFinder::OnStreamFound);
  connect(&search_, &NetworkSearch::runningChanged, this,
          &SourceFinder::OnSearchingChanged);
  // This search only brings back what is lost, new things wait for Refresh.
  connect(&lost_search_, &NetworkSearch::agentFound, this,
          [this](const QString& id, const QHostAddress& address, quint16 port) {
            if (agents_.contains(id)) OnAgentFound(id, address, port);
          });
  connect(&lost_search_, &NetworkSearch::streamFound, this,
          [this](const LslAnswer& answer, const QHostAddress& address) {
            if (FindStream(answer) != nullptr) OnStreamFound(answer, address);
          });
  connect(&lost_search_, &NetworkSearch::runningChanged, this,
          &SourceFinder::SearchLost);
  for (const SourceList* list : {&devices_, &streams_}) {
    connect(list, &SourceList::rowsInserted, this, &SourceFinder::OnChange);
    connect(list, &SourceList::rowsRemoved, this, &SourceFinder::OnChange);
  }
}

QStringList SourceFinder::added_addresses() const {
  QStringList addresses = file_.value("addedAddresses").toStringList();
  // The file could have been changed by hand.
  addresses.removeIf(
      [](const QString& address) { return !isAddress(address); });
  return addresses;
}

bool SourceFinder::start_lost_devices() const {
  return file_.value("startLostDevices", true).toBool();
}

void SourceFinder::set_start_lost_devices(bool on) {
  file_.setValue("startLostDevices", on);
  for (Source* device : devices_.sources()) device->set_start_again(on);
  emit startLostDevicesChanged();
}

QStringList SourceFinder::connected_addresses() const {
  QStringList addresses;
  for (const Source* source : Sources()) {
    if (source->contact()) addresses += addresses_.value(source->parent());
  }
  return addresses;
}

bool SourceFinder::alert() const {
  const QList<Source*> sources = Sources();
  return std::any_of(sources.begin(), sources.end(), [](const Source* source) {
    return source->lost() || !source->warning().isEmpty();
  });
}

void SourceFinder::search() {
  wanted_.clear();
  search_.Start(added_addresses());
}

bool SourceFinder::isAddress(const QString& text) {
  const QHostAddress address(text);
  // Qt accepts also shorter texts, "10.5" is 10.0.0.5 for it.
  return address.protocol() == QHostAddress::IPv4Protocol &&
         address.toString() == text;
}

void SourceFinder::connectTo(const QString& address) {
  wanted_ = address;
  search_.Start(added_addresses() << address);
}

void SourceFinder::removeAddress(const QString& address) {
  QStringList addresses = added_addresses();
  addresses.removeAll(address);
  SaveAddresses(addresses);
}

void SourceFinder::OnAgentFound(const QString& id, const QHostAddress& address,
                                quint16 port) {
  AgentConnection* agent = agents_.value(id);
  if (agent == nullptr) {
    agent = new AgentConnection(this);
    agents_.insert(id, agent);
    connect(agent, &AgentConnection::added, this, &SourceFinder::AddDevice);
    connect(agent, &AgentConnection::removed, &devices_, &SourceList::Remove);
    connect(agent, &AgentConnection::closed, this, [this, id, agent] {
      agents_.remove(id);
      addresses_.remove(agent);
      agent->deleteLater();
    });
  }
  const bool connected = agent->running();
  // The computer can have another address now.
  if (!connected) addresses_.remove(agent);
  AddAddress(agent, address);
  // Last, because it can fail at once.
  if (!connected) agent->Open(address, port);
}

void SourceFinder::OnStreamFound(const LslAnswer& answer,
                                 const QHostAddress& address) {
  if (IsDeviceStream(answer.source_id)) return;
  LslStream* stream = FindStream(answer);
  const bool known = stream != nullptr;
  if (!known) {
    stream = new LslStream(answer, address, this);
    lsl_streams_.append(stream);
    connect(stream, &LslStream::closed, this,
            [this, stream] { RemoveStream(stream); });
    connect(stream->source(), &Source::changed, this, &SourceFinder::OnChange);
  } else if (!stream->source()->contact()) {
    addresses_.remove(stream);
    stream->Return(answer, address);
  }
  AddAddress(stream, address);
  if (!known) streams_.Add(stream->source());
}

LslStream* SourceFinder::FindStream(const LslAnswer& answer) const {
  for (LslStream* stream : lsl_streams_) {
    if (stream->uid() == answer.uid) return stream;
  }
  for (LslStream* stream : lsl_streams_) {
    if (stream->IsRestarted(answer)) return stream;
  }
  return nullptr;
}

void SourceFinder::SearchLost() {
  QStringList addresses;
  for (const Source* source : Sources()) {
    if (!source->contact()) addresses += addresses_.value(source->parent());
  }
  if (addresses.isEmpty()) return;
  addresses += added_addresses();
  addresses.removeDuplicates();
  lost_search_.Start(addresses);
}

void SourceFinder::AddDevice(Source* device) {
  device->set_start_again(start_lost_devices());
  connect(device, &Source::changed, this, &SourceFinder::RemoveDeviceStreams);
  connect(device, &Source::changed, this, &SourceFinder::OnChange);
  devices_.Add(device);
  RemoveDeviceStreams();
}

bool SourceFinder::IsDeviceStream(const QString& source_id) const {
  // Some streams have no id, and a device that does not stream has none too.
  if (source_id.isEmpty()) return false;
  for (const Source* device : devices_.sources()) {
    if (device->source_id() == source_id) return true;
  }
  return false;
}

void SourceFinder::RemoveDeviceStreams() {
  // A copy, because the list can change here.
  const QList<LslStream*> streams = lsl_streams_;
  for (LslStream* stream : streams) {
    if (IsDeviceStream(stream->source()->source_id())) RemoveStream(stream);
  }
}

void SourceFinder::RemoveStream(LslStream* stream) {
  // It is deleted a moment later and must not call this again.
  stream->disconnect(this);
  streams_.Remove(stream->source());
  lsl_streams_.removeOne(stream);
  addresses_.remove(stream);
  stream->deleteLater();
}

void SourceFinder::OnSearchingChanged() {
  emit searchingChanged();
  if (!searching()) CheckWanted();
}

void SourceFinder::AddAddress(const QObject* program,
                              const QHostAddress& address) {
  QStringList& addresses = addresses_[program];
  const QString text = address.toString();
  if (!addresses.contains(text)) addresses.append(text);
  OnChange();
}

QList<Source*> SourceFinder::Sources() const {
  return devices_.sources() + streams_.sources();
}

void SourceFinder::OnChange() {
  SearchLost();
  emit connectedAddressesChanged();
  emit alertChanged();
  CheckWanted();
}

void SourceFinder::CheckWanted() {
  Source* source = FindWanted(devices_);
  // A device is more important, so a stream has to wait for the end of the
  // search.
  if (source == nullptr && !searching()) source = FindWanted(streams_);
  if (source == nullptr) return;
  QStringList addresses = added_addresses();
  if (!addresses.contains(wanted_)) SaveAddresses(addresses << wanted_);
  wanted_.clear();
  emit connectedTo(source);
}

Source* SourceFinder::FindWanted(const SourceList& list) const {
  for (Source* source : list.sources()) {
    const QStringList addresses = addresses_.value(source->parent());
    if (source->contact() && addresses.contains(wanted_)) return source;
  }
  return nullptr;
}

void SourceFinder::SaveAddresses(const QStringList& addresses) {
  file_.setValue("addedAddresses", addresses);
  emit addedAddressesChanged();
}

}  // namespace yggdrasil
