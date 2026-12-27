#ifndef YGGDRASIL_PLUGINS_VIEWER_SOURCE_GROUPS_H_
#define YGGDRASIL_PLUGINS_VIEWER_SOURCE_GROUPS_H_

#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QtQmlIntegration>

#include "common/acquisition_connection.h"

namespace yggdrasil {

// Sources for the window. Every kind of data is one group on the bar.
class SourceGroups : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("main() creates the groups")
  Q_PROPERTY(bool connected READ connected NOTIFY changed)
  // Names of the groups in the order of the bar
  Q_PROPERTY(QStringList groups READ groups NOTIFY groupsChanged)
  // Every source has "name", "group" and "lost"
  Q_PROPERTY(QVariantList sources READ sources NOTIFY changed)

 public:
  explicit SourceGroups(const AcquisitionConnection* acquisition,
                        QObject* parent = nullptr);

  bool connected() const { return acquisition_->connected(); }
  QStringList groups() const { return groups_; }
  QVariantList sources() const;

 signals:
  void changed();
  void groupsChanged();

 private:
  void Update();

  const AcquisitionConnection* const acquisition_;
  QStringList groups_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_VIEWER_SOURCE_GROUPS_H_
