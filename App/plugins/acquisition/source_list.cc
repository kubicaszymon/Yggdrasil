#include "plugins/acquisition/source_list.h"

#include <QCollator>
#include <QLocale>
#include <algorithm>

namespace yggdrasil {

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

void SourceList::OnFound(const QString& id, const QHostAddress& address,
                         quint16 port) {
  if (agents_.contains(id)) return;
  auto* agent = new AgentConnection(this);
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
}

void SourceList::Remove(Source* source) {
  const int row = static_cast<int>(sources_.indexOf(source));
  beginRemoveRows({}, row, row);
  sources_.removeAt(row);
  endRemoveRows();
}

}  // namespace yggdrasil
