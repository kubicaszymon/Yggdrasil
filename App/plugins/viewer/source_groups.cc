#include "plugins/viewer/source_groups.h"

#include <QVariantMap>

namespace yggdrasil {
namespace {

// These groups come first, in this order.
const char* const kKnownGroups[] = {"EEG", "Cameras", "Sound"};

QString GroupName(const QString& type) {
  if (type.compare("EEG", Qt::CaseInsensitive) == 0) return "EEG";
  if (type.startsWith("Video", Qt::CaseInsensitive)) return "Cameras";
  if (type.compare("Audio", Qt::CaseInsensitive) == 0) return "Sound";
  return type.isEmpty() ? "Other" : type;
}

}  // namespace

SourceGroups::SourceGroups(const AcquisitionConnection* acquisition,
                           QObject* parent)
    : QObject(parent), acquisition_(acquisition) {
  connect(acquisition_, &AcquisitionConnection::changed, this,
          &SourceGroups::Update);
}

QVariantList SourceGroups::sources() const {
  QVariantList list;
  for (const DataSource& source : acquisition_->sources()) {
    list.append(QVariantMap{{"name", source.name},
                            {"group", GroupName(source.type)},
                            {"lost", source.lost}});
  }
  return list;
}

void SourceGroups::Update() {
  QStringList found;
  for (const DataSource& source : acquisition_->sources()) {
    found.append(GroupName(source.type));
  }
  found.removeDuplicates();
  found.sort(Qt::CaseInsensitive);
  QStringList groups;
  for (const char* name : kKnownGroups) {
    if (found.removeOne(name)) groups.append(name);
  }
  groups += found;

  if (groups != groups_) {
    groups_ = groups;
    emit groupsChanged();
  }
  emit changed();
}

}  // namespace yggdrasil
