#include "plugins/acquisition/source_finder.h"

#include <QTimer>
#include <algorithm>
#include <chrono>
#include <optional>

namespace yggdrasil {
namespace {

// Enough for an answer of a stream that still works
constexpr std::chrono::milliseconds kAnswerTime(300);

}  // namespace

SourceFinder::SourceFinder(QObject* parent) : QObject(parent) {
  connect(&search_, &NetworkSearch::agentFound, this,
          &SourceFinder::OnAgentFound);
  connect(&search_, &NetworkSearch::streamFound, this,
          [this](const LslAnswer& answer, const QHostAddress& address) {
            OnStreamFound(answer, address, /*add=*/true);
          });
  connect(&search_, &NetworkSearch::runningChanged, this,
          &SourceFinder::OnSearchingChanged);
  // This search only brings back what is lost, new things wait for Refresh.
  connect(&lost_search_, &NetworkSearch::agentFound, this,
          [this](const QString& id, const QHostAddress& address, quint16 port) {
            if (agents_.contains(id)) OnAgentFound(id, address, port);
          });
  connect(&lost_search_, &NetworkSearch::streamFound, this,
          [this](const LslAnswer& answer, const QHostAddress& address) {
            OnStreamFound(answer, address, /*add=*/false);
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

QJsonArray SourceFinder::Save() const {
  const auto addresses = [this](const QObject* program) {
    return QJsonArray::fromStringList(addresses_.value(program));
  };
  QJsonArray saved;
  for (auto agent = agents_.begin(); agent != agents_.end(); ++agent) {
    const QJsonArray devices = agent.value()->Save();
    if (devices.isEmpty()) continue;
    saved.append(QJsonObject{{"agent", agent.key()},
                             {"addresses", addresses(agent.value())},
                             {"devices", devices}});
  }
  for (const LslStream* stream : lsl_streams_) {
    if (!stream->source()->in_use()) continue;
    QJsonObject source = stream->Save();
    source["addresses"] = addresses(stream);
    saved.append(source);
  }
  return saved;
}

void SourceFinder::Restore(const QJsonArray& sources) {
  for (const QJsonValue& saved : sources) {
    const QStringList addresses = saved["addresses"].toVariant().toStringList();
    if (saved["agent"].isString()) {
      AgentConnection* agent = MakeAgent(saved["agent"].toString());
      addresses_.insert(agent, addresses);
      agent->Restore(saved["devices"].toArray());
      continue;
    }
    const std::optional<LslAnswer> answer =
        ReadLslDescription(saved["lsl"].toString());
    if (!answer) continue;
    LslStream* stream =
        MakeStream(*answer, QHostAddress(saved["address"].toString()));
    addresses_.insert(stream, addresses);
    stream->source()->Restore(saved.toObject());
    streams_.Add(stream->source());
  }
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
  if (agent == nullptr) agent = MakeAgent(id);
  const bool connected = agent->running();
  // The computer can have another address now.
  if (!connected) addresses_.remove(agent);
  AddAddress(agent, address);
  // Last, because it can fail at once.
  if (!connected) agent->Open(address, port);
}

void SourceFinder::OnStreamFound(const LslAnswer& answer,
                                 const QHostAddress& address, bool add) {
  QElapsedTimer time;
  time.start();
  const auto update = [this, answer, address, add, time] {
    UpdateStreams(answer, address, add, time);
  };
  bool asked = false;
  if (FindStream(answer.uid) == nullptr) {
    // It can be a program from the list after a restart or another copy of it.
    // Only after a restart its old stream does not answer any more.
    for (LslStream* old : lsl_streams_) {
      if (!old->LooksLike(answer)) continue;
      old->Ask();
      asked = true;
    }
  }
  if (asked) {
    QTimer::singleShot(kAnswerTime, this, update);
  } else {
    update();
  }
}

void SourceFinder::UpdateStreams(const LslAnswer& answer,
                                 const QHostAddress& address, bool add,
                                 const QElapsedTimer& time) {
  if (IsDeviceStream(answer.source_id)) return;
  LslStream* stream = FindStream(answer.uid);
  if (stream == nullptr) {
    for (LslStream* old : lsl_streams_) {
      if (!old->LooksLike(answer) || old->AnsweredSince(time)) continue;
      // Its data was there a moment ago, so nobody knows yet. When it is lost,
      // the search for it finds the new stream again.
      if (old->source()->receiving()) return;
      stream = old;
      break;
    }
  }
  const bool known = stream != nullptr;
  if (!known && !add) return;
  if (!known) {
    stream = MakeStream(answer, address);
  } else if (stream->uid() != answer.uid || !stream->source()->contact()) {
    addresses_.remove(stream);
    stream->Return(answer, address);
  }
  AddAddress(stream, address);
  if (!known) streams_.Add(stream->source());
}

AgentConnection* SourceFinder::MakeAgent(const QString& id) {
  auto* agent = new AgentConnection(this);
  agents_.insert(id, agent);
  connect(agent, &AgentConnection::added, this, &SourceFinder::AddDevice);
  connect(agent, &AgentConnection::removed, &devices_, &SourceList::Remove);
  connect(agent, &AgentConnection::closed, this, [this, id, agent] {
    agents_.remove(id);
    addresses_.remove(agent);
    agent->deleteLater();
  });
  return agent;
}

LslStream* SourceFinder::MakeStream(const LslAnswer& answer,
                                    const QHostAddress& address) {
  auto* stream = new LslStream(answer, address, this);
  lsl_streams_.append(stream);
  connect(stream, &LslStream::closed, this,
          [this, stream] { RemoveStream(stream); });
  connect(stream->source(), &Source::changed, this, &SourceFinder::OnChange);
  return stream;
}

LslStream* SourceFinder::FindStream(const QString& uid) const {
  for (LslStream* stream : lsl_streams_) {
    if (stream->uid() == uid) return stream;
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
  lsl_streams_.removeOne(stream);
  addresses_.remove(stream);
  streams_.Remove(stream->source());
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
  emit changed();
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
