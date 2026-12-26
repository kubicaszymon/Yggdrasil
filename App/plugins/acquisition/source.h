#ifndef YGGDRASIL_PLUGINS_ACQUISITION_SOURCE_H_
#define YGGDRASIL_PLUGINS_ACQUISITION_SOURCE_H_

#include <QElapsedTimer>
#include <QHostAddress>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QtQmlIntegration>
#include <memory>

#include "plugins/acquisition/lsl_messages.h"
#include "plugins/acquisition/setting.h"
#include "plugins/acquisition/stream_receiver.h"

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
  Q_PROPERTY(QString address READ address NOTIFY changed)
  // Empty for an LSL stream
  Q_PROPERTY(QList<yggdrasil::Setting*> settings READ settings CONSTANT)
  // Only an agent can start and stop its device, an LSL stream has none
  Q_PROPERTY(bool hasAgent READ has_agent CONSTANT)
  // For the user, e.g. "Ready"
  Q_PROPERTY(QString stateName READ state_name NOTIFY changed)
  // Its data comes to this computer
  Q_PROPERTY(bool receiving READ receiving NOTIFY changed)
  // For how long the data comes, e.g. "12 s", empty when it does not
  Q_PROPERTY(QString streamingTime READ streaming_time NOTIFY changed)
  // The data should come, but it does not
  Q_PROPERTY(bool lost READ lost NOTIFY changed)
  // For how long it is lost, e.g. "12 s", empty when it is not
  Q_PROPERTY(QString lostTime READ lost_time NOTIFY changed)
  // The device has started or is lost, so its settings cannot be changed. An
  // LSL stream works all the time.
  Q_PROPERTY(bool working READ working NOTIFY changed)
  // After a click both are false until the agent answers
  Q_PROPERTY(bool canStart READ can_start NOTIFY changed)
  Q_PROPERTY(bool canStop READ can_stop NOTIFY changed)
  // Why the agent refused the last Start, otherwise empty
  Q_PROPERTY(QString refusal READ refusal NOTIFY changed)
  // It streams without a Start here, so the user decides if its data comes
  Q_PROPERTY(bool canConnect READ can_connect NOTIFY changed)
  Q_PROPERTY(bool connected READ connected WRITE set_connected NOTIFY changed)
  // Only an LSL stream has these three, a device has them in its settings
  Q_PROPERTY(QString rate READ rate NOTIFY changed)
  Q_PROPERTY(int channelCount READ channel_count NOTIFY changed)
  // Known when the data comes, but some streams do not tell them
  Q_PROPERTY(QStringList channelNames READ channel_names NOTIFY changed)

 public:
  // A device, its description comes from the message "devices". The address is
  // 127.0.0.1 for everything on this computer.
  Source(const QJsonObject& description, const QHostAddress& address,
         QObject* parent);
  // An LSL stream without an agent
  Source(const LslAnswer& stream, const QHostAddress& address, QObject* parent);

  QString name() const { return name_; }
  QString type() const { return type_; }
  QString kind() const { return kind_; }
  QString address() const;
  QList<Setting*> settings() const { return settings_; }
  bool has_agent() const { return has_agent_; }
  QString state_name() const;
  bool receiving() const;
  QString streaming_time() const;
  bool lost() const;
  QString lost_time() const;
  bool working() const { return started() || lost(); }
  bool can_start() const;
  bool can_stop() const;
  QString refusal() const { return refusal_; }
  bool can_connect() const;
  bool connected() const { return connected_; }
  void set_connected(bool connected);
  QString rate() const { return rate_; }
  int channel_count() const { return channel_count_; }
  QStringList channel_names() const;
  // The name of its LSL stream, empty when it does not stream
  QString source_id() const { return source_id_; }
  // Somebody here wants its data.
  bool in_use() const { return started_here_ || connected_; }
  // The agent or the LSL stream answers.
  bool contact() const { return contact_; }

  // Takes a new description from the agent. It also means that there is
  // contact.
  void Update(const QJsonObject& description, const QHostAddress& address);
  // The same for an LSL stream, it can have a new uid.
  void Update(const LslAnswer& stream, const QHostAddress& address);
  void LoseContact();
  // The agent did not start the device.
  void Refuse(const QString& reason);

  Q_INVOKABLE void start();
  Q_INVOKABLE void stop();
  // The data of a lost source is not wanted any more.
  Q_INVOKABLE void stopSearching();

 signals:
  void changed();
  // There is no contact, and nobody here waits for it any more.
  void abandoned();
  // The LSL stream has closed the connection.
  void streamEnded();
  // The agent has to do it
  void startRequested(const QJsonObject& values);
  void stopRequested();

 private:
  bool started() const { return state_ == "starting" || state_ == "streaming"; }
  void SetStream(const LslAnswer& stream);
  // There is contact again or the stream is another one.
  void OnContact(bool same_stream);
  // Receives the stream only when somebody here wants it.
  void UpdateReceiver();
  // Every change ends with this. It also counts the time without data.
  void OnChange();

  const QString name_;
  const QString type_;
  const QString kind_;
  QHostAddress address_;
  const bool has_agent_;
  // Empty for a device, because every start gives it a new one
  QString uid_;
  QString rate_;
  int channel_count_ = 0;
  QList<Setting*> settings_;
  // In the words of the agent, e.g. "ready" or "streaming"
  QString state_;
  QString source_id_;
  // True after Start and Stop, until the agent answers
  bool waiting_ = false;
  QString refusal_;
  // Its data comes after a Start here or when the user has connected it.
  bool started_here_ = false;
  bool connected_ = false;
  bool contact_ = true;
  // Valid when lost
  QElapsedTimer lost_time_;
  QTimer lost_timer_;
  // Null when nobody here wants the data or there is none
  std::unique_ptr<StreamReceiver> receiver_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_ACQUISITION_SOURCE_H_
