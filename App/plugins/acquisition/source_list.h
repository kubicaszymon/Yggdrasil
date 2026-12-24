#ifndef YGGDRASIL_PLUGINS_ACQUISITION_SOURCE_LIST_H_
#define YGGDRASIL_PLUGINS_ACQUISITION_SOURCE_LIST_H_

#include <QAbstractListModel>
#include <QByteArray>
#include <QHash>
#include <QList>
#include <QVariant>
#include <QtQmlIntegration>

#include "plugins/acquisition/source.h"

namespace yggdrasil {

// Sources for the window, sorted by name.
class SourceList : public QAbstractListModel {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("SourceFinder has the lists")

 public:
  using QAbstractListModel::QAbstractListModel;

  const QList<Source*>& sources() const { return sources_; }
  void Add(Source* source);
  void Remove(Source* source);

  int rowCount(const QModelIndex& parent = {}) const override;
  QVariant data(const QModelIndex& index, int role) const override;
  QHash<int, QByteArray> roleNames() const override;

 private:
  QList<Source*> sources_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_ACQUISITION_SOURCE_LIST_H_
