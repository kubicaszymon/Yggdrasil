#include "plugins/acquisition/source_list.h"

#include <QCollator>
#include <QLocale>
#include <algorithm>
#include <utility>

namespace yggdrasil {

namespace {

// An agent is the parent of its sources.
const QStringList& AddressesOf(const Source* source) {
  return static_cast<const AgentConnection*>(source->parent())->addresses();
}

}  // namespace

SourceList::SourceList(QObject* parent) : QAbstractListModel(parent) {
  connect(&search_, &AgentSearch::runningChanged, this,
          &SourceList::searchingChanged);
  connect(&search_, &AgentSearch::found, this, &SourceList::OnFound);
}

int SourceList::rowCount(const QModelIndex& parent) const {
  return parent.isValid() ? 0 : static_cast<int>(sources_.size());
}

QVariant SourceList::data(const QModelIndex& index, int role) const {
  if (!index.isValid() || role != Qt::UserRole) return {};
  return QVariant::fromValue(sources_[index.row()]);
}

QHash<int, QByteArray> SourceList::roleNames() const {
  return {{Qt::UserRole, "source"}};
}

QStringList SourceList::added_addresses() const {
  QStringList addresses = file_.value("addedAddresses").toStringList();
  // The file could have been changed by hand.
  addresses.removeIf(
      [](const QString& address) { return !isAddress(address); });
  return addresses;
}

QStringList SourceList::connected_addresses() const {
  QStringList addresses;
  for (const Source* source : sources_) addresses += AddressesOf(source);
  return addresses;
}

void SourceList::search() {
  wanted_.clear();
  search_.Start(added_addresses());
}

bool SourceList::isAddress(const QString& text) {
  const QHostAddress address(text);
  // Qt accepts also shorter texts, "10.5" is 10.0.0.5 for it.
  return address.protocol() == QHostAddress::IPv4Protocol &&
         address.toString() == text;
}

void SourceList::connectTo(const QString& address) {
  wanted_ = address;
  search_.Start(added_addresses() << address);
}

void SourceList::removeAddress(const QString& address) {
  QStringList addresses = added_addresses();
  addresses.removeAll(address);
  SaveAddresses(addresses);
}

void SourceList::OnFound(const QString& id, const QHostAddress& address,
                         quint16 port) {
  AgentConnection* agent = agents_.value(id);
  if (agent == nullptr) {
    agent = new AgentConnection(this);
    agents_.insert(id, agent);
    connect(agent, &AgentConnection::added, this, &SourceList::Add);
    connect(agent, &AgentConnection::removed, this, &SourceList::Remove);
    connect(agent, &AgentConnection::closed, this, [this, id, agent] {
      agents_.remove(id);
      agent->deleteLater();
    });
    // Last, because it can fail at once.
    agent->Open(address, port);
  }
  agent->AddAddress(address.toString());
  emit connectedAddressesChanged();
  CheckWanted();
}

void SourceList::Add(Source* source) {
  QCollator collator(QLocale::English);
  collator.setCaseSensitivity(Qt::CaseInsensitive);
  // "Camera 2" is before "Camera 10".
  collator.setNumericMode(true);
  const auto place =
      std::upper_bound(sources_.begin(), sources_.end(), source,
                       [&collator](const Source* a, const Source* b) {
                         return collator.compare(a->name(), b->name()) < 0;
                       });
  const int row = static_cast<int>(place - sources_.begin());
  beginInsertRows({}, row, row);
  sources_.insert(place, source);
  endInsertRows();
  emit connectedAddressesChanged();
  CheckWanted();
}

void SourceList::Remove(Source* source) {
  const int row = static_cast<int>(sources_.indexOf(source));
  beginRemoveRows({}, row, row);
  sources_.removeAt(row);
  endRemoveRows();
  emit connectedAddressesChanged();
}

void SourceList::CheckWanted() {
  for (Source* source : std::as_const(sources_)) {
    if (!AddressesOf(source).contains(wanted_)) continue;
    QStringList addresses = added_addresses();
    if (!addresses.contains(wanted_)) SaveAddresses(addresses << wanted_);
    wanted_.clear();
    emit connectedTo(source);
    return;
  }
}

void SourceList::SaveAddresses(const QStringList& addresses) {
  file_.setValue("addedAddresses", addresses);
  emit addedAddressesChanged();
}

}  // namespace yggdrasil
