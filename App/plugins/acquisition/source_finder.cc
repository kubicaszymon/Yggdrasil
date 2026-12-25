#include "plugins/acquisition/source_finder.h"

namespace yggdrasil {

SourceFinder::SourceFinder(QObject* parent) : QObject(parent) {
  connect(&search_, &NetworkSearch::agentFound, this,
          &SourceFinder::OnAgentFound);
  connect(&search_, &NetworkSearch::streamFound, this,
          &SourceFinder::OnStreamFound);
  connect(&search_, &NetworkSearch::runningChanged, this,
          &SourceFinder::OnSearchingChanged);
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

QStringList SourceFinder::connected_addresses() const {
  QStringList addresses;
  for (const SourceList* list : {&devices_, &streams_}) {
    for (const Source* source : list->sources()) {
      addresses += addresses_.value(source->parent());
    }
  }
  return addresses;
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
  const bool known = agent != nullptr;
  if (!known) {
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
  AddAddress(agent, address);
  // Last, because it can fail at once.
  if (!known) agent->Open(address, port);
}

void SourceFinder::OnStreamFound(const LslAnswer& answer,
                                 const QHostAddress& address) {
  if (IsDeviceStream(answer.source_id)) return;
  LslStream* stream = lsl_streams_.value(answer.uid);
  const bool known = stream != nullptr;
  if (!known) {
    stream = new LslStream(answer, address, this);
    lsl_streams_.insert(answer.uid, stream);
    connect(stream, &LslStream::closed, this,
            [this, stream] { RemoveStream(stream); });
  }
  AddAddress(stream, address);
  if (!known) streams_.Add(stream->source());
}

void SourceFinder::AddDevice(Source* device) {
  connect(device, &Source::changed, this, &SourceFinder::RemoveDeviceStreams);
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
  // values() makes a copy, so the hash can change here.
  for (LslStream* stream : lsl_streams_.values()) {
    if (IsDeviceStream(stream->source()->source_id())) RemoveStream(stream);
  }
}

void SourceFinder::RemoveStream(LslStream* stream) {
  // It is deleted a moment later and must not call this again.
  stream->disconnect(this);
  streams_.Remove(stream->source());
  lsl_streams_.remove(stream->uid());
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

void SourceFinder::OnChange() {
  emit connectedAddressesChanged();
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
    if (addresses_.value(source->parent()).contains(wanted_)) return source;
  }
  return nullptr;
}

void SourceFinder::SaveAddresses(const QStringList& addresses) {
  file_.setValue("addedAddresses", addresses);
  emit addedAddressesChanged();
}

}  // namespace yggdrasil
