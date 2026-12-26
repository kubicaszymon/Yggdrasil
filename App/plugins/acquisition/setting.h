#ifndef YGGDRASIL_PLUGINS_ACQUISITION_SETTING_H_
#define YGGDRASIL_PLUGINS_ACQUISITION_SETTING_H_

#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QtQmlIntegration>

namespace yggdrasil {

// One thing that can be set in a device, for example its sampling rate. It
// also keeps what the user has chosen.
class Setting : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Every source creates its own settings")
  Q_PROPERTY(QString name READ name CONSTANT)
  // For example "Hz", it can be empty
  Q_PROPERTY(QString unit READ unit CONSTANT)
  // True when any number of options can be chosen, false when only one
  Q_PROPERTY(bool many READ many CONSTANT)
  Q_PROPERTY(QStringList options READ options CONSTANT)
  // Where every option is on the head (QPointF), empty when it is not there
  Q_PROPERTY(QVariantList places READ places CONSTANT)
  // One value for every option
  Q_PROPERTY(QList<bool> chosen READ chosen NOTIFY chosenChanged)
  Q_PROPERTY(int chosenCount READ chosen_count NOTIFY chosenChanged)
  // What was chosen at the last Expect()
  Q_PROPERTY(QList<bool> expected READ expected NOTIFY expectedChanged)

 public:
  // The description comes from the message "devices".
  Setting(const QJsonObject& description, QObject* parent);

  QString id() const { return id_; }
  QString name() const { return name_; }
  QString unit() const { return unit_; }
  bool many() const { return many_; }
  QStringList options() const { return options_; }
  QVariantList places() const { return places_; }
  QList<bool> chosen() const { return chosen_; }
  int chosen_count() const { return static_cast<int>(chosen_.count(true)); }

  QList<bool> expected() const { return expected_; }
  bool changed() const { return chosen_ != expected_; }

  void set_value(const QJsonValue& value);
  // The device should work with what is chosen now.
  void Expect();
  // As in the messages: one option or a list of them. Undefined when none of
  // the options was chosen and one is needed.
  QJsonValue expected_value() const { return ToJson(expected_); }

  // For the return after a crash of the plugin
  QJsonObject Save() const;
  void Restore(const QJsonObject& saved);

  // One of many is added or removed, otherwise it replaces the chosen one.
  Q_INVOKABLE void click(int option);
  Q_INVOKABLE void setAll(bool chosen);

 signals:
  void chosenChanged();
  void expectedChanged();

 private:
  QJsonValue ToJson(const QList<bool>& chosen) const;

  const QString id_;
  const QString name_;
  const QString unit_;
  const bool many_;
  // As the device has written them, texts or numbers
  const QJsonArray raw_options_;
  QStringList options_;
  QVariantList places_;
  QList<bool> chosen_;
  QList<bool> expected_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_ACQUISITION_SETTING_H_
