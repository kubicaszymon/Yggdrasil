#include "plugins/acquisition/saved_sources.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <chrono>

namespace yggdrasil {
namespace {

constexpr char kKey[] = "usedSources";

// After a longer break the sources do not come back by themselves.
constexpr std::chrono::minutes kLongestBreak(10);

constexpr std::chrono::seconds kTrialTime(10);

// The time in the file shows when the plugin still worked.
constexpr std::chrono::minutes kWriteInterval(1);

}  // namespace

SavedSources::SavedSources(SourceFinder* finder, QObject* parent)
    : QObject(parent), finder_(finder) {
  const QJsonArray sources = Take();
  finder_->Restore(sources);
  trial_ = !sources.isEmpty();
  if (trial_) timer_.start(kTrialTime);
  connect(&timer_, &QTimer::timeout, this, &SavedSources::Write);
  connect(finder_, &SourceFinder::changed, this, &SavedSources::OnChange);
  // Shutting down Windows is a normal end too.
  connect(qApp, &QCoreApplication::aboutToQuit, this, &SavedSources::Remove);
}

void SavedSources::Remove() {
  timer_.stop();
  finder_->disconnect(this);
  file_.remove(kKey);
  file_.sync();
}

QJsonArray SavedSources::Take() {
  const QJsonDocument saved =
      QJsonDocument::fromJson(file_.value(kKey).toByteArray());
  // At once, because the plugin can crash again very soon
  file_.remove(kKey);
  file_.sync();
  const std::chrono::seconds age(QDateTime::currentSecsSinceEpoch() -
                                 saved["time"].toInteger());
  // The clock of the computer can also go back.
  if (std::chrono::abs(age) > kLongestBreak) return {};
  return saved["sources"].toArray();
}

void SavedSources::OnChange() {
  if (!trial_ && finder_->Save() != sources_) Write();
}

void SavedSources::Write() {
  trial_ = false;
  timer_.start(kWriteInterval);
  sources_ = finder_->Save();
  if (sources_.isEmpty()) {
    file_.remove(kKey);
    return;
  }
  const QJsonObject saved{{"time", QDateTime::currentSecsSinceEpoch()},
                          {"sources", sources_}};
  file_.setValue(kKey, QJsonDocument(saved).toJson(QJsonDocument::Compact));
}

}  // namespace yggdrasil
