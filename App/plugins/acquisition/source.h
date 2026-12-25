#ifndef YGGDRASIL_PLUGINS_ACQUISITION_SOURCE_H_
#define YGGDRASIL_PLUGINS_ACQUISITION_SOURCE_H_

#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>
#include <QtQmlIntegration>

#include "plugins/acquisition/setting.h"

namespace yggdrasil {

// One row of the list: a device described by its agent or an LSL stream. Later
// only its state changes.
class Source : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Agents and streams create the sources")
  Q_PROPERTY(QString name READ name CONSTANT)
  // Short type for the list, e.g. "EEG"
  Q_PROPERTY(QString type READ type CONSTANT)
  // Long type for the details, e.g. "EEG amplifier" or "LSL stream"
  Q_PROPERTY(QString kind READ kind CONSTANT)
  // IP address or "this computer"
  Q_PROPERTY(QString address READ address CONSTANT)
  // Empty for an LSL stream
  Q_PROPERTY(QList<yggdrasil::Setting*> settings READ settings CONSTANT)
  // In the words of the agent, e.g. "ready" or "streaming"
  Q_PROPERTY(QString state READ state NOTIFY stateChanged)

 public:
  // The description comes from the message "devices".
  Source(const QJsonObject& description, const QString& address,
         QObject* parent);

  QString name() const { return name_; }
  QString type() const { return type_; }
  QString kind() const { return kind_; }
  QString address() const { return address_; }
  QList<Setting*> settings() const { return settings_; }
  QString state() const { return state_; }
  void set_state(const QString& state);

 signals:
  void stateChanged();

 private:
  const QString name_;
  const QString type_;
  const QString kind_;
  const QString address_;
  QList<Setting*> settings_;
  QString state_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_ACQUISITION_SOURCE_H_
