#ifndef YGGDRASIL_PLUGINS_ACQUISITION_SOURCE_H_
#define YGGDRASIL_PLUGINS_ACQUISITION_SOURCE_H_

#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>
#include <QtQmlIntegration>

#include "plugins/acquisition/setting.h"

namespace yggdrasil {

// One row of the list: a device described by its agent or an LSL stream.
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
  // Only an agent can start and stop its device, an LSL stream has none
  Q_PROPERTY(bool hasAgent READ has_agent CONSTANT)
  // In the words of the agent, e.g. "ready" or "streaming"
  Q_PROPERTY(QString state READ state NOTIFY changed)
  // The state for the user, e.g. "Ready"
  Q_PROPERTY(QString stateName READ state_name NOTIFY changed)
  // The device has started, so its settings cannot be changed
  Q_PROPERTY(bool working READ working NOTIFY changed)
  // After a click both are false until the agent answers
  Q_PROPERTY(bool canStart READ can_start NOTIFY changed)
  Q_PROPERTY(bool canStop READ can_stop NOTIFY changed)
  // Why the agent refused the last Start, otherwise empty
  Q_PROPERTY(QString refusal READ refusal NOTIFY changed)

 public:
  // The description comes from the message "devices".
  Source(const QJsonObject& description, const QString& address,
         QObject* parent);

  QString name() const { return name_; }
  QString type() const { return type_; }
  QString kind() const { return kind_; }
  QString address() const { return address_; }
  QList<Setting*> settings() const { return settings_; }
  bool has_agent() const { return has_agent_; }
  QString state() const { return state_; }
  QString state_name() const;
  bool working() const { return state_ == "starting" || state_ == "streaming"; }
  bool can_start() const;
  bool can_stop() const { return working() && !waiting_; }
  QString refusal() const { return refusal_; }

  // Takes a new description from the agent.
  void Update(const QJsonObject& description);
  // The agent did not start the device.
  void Refuse(const QString& reason);

  Q_INVOKABLE void start();
  Q_INVOKABLE void stop();

 signals:
  void changed();
  // The agent has to do it
  void startRequested(const QJsonObject& values);
  void stopRequested();

 private:
  const QString name_;
  const QString type_;
  const QString kind_;
  const QString address_;
  const bool has_agent_;
  QList<Setting*> settings_;
  QString state_;
  // True after Start and Stop, until the agent answers
  bool waiting_ = false;
  QString refusal_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_ACQUISITION_SOURCE_H_
