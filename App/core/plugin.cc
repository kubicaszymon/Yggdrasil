#include "core/plugin.h"

#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <chrono>

namespace yggdrasil {

Plugin::Plugin(const QDir& folder, QObject* parent)
    : QObject(parent), folder_name_(folder.dirName()) {
  const QString problem = ReadJson(folder);
  if (problem.isEmpty()) {
    status_ = Stopped;
  } else {
    SetBroken(problem);
  }

  // Messages of the plugin appear in the console of the core.
  process_.setProcessChannelMode(QProcess::ForwardedChannels);
  connect(&process_, &QProcess::finished, this, &Plugin::OnFinished);
  connect(&process_, &QProcess::errorOccurred, this,
          [this](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart) {
              SetStatus(Stopped, Problem("does not start"));
            }
          });

  stop_timer_.setSingleShot(true);
  stop_timer_.setInterval(std::chrono::seconds(10));
  connect(&stop_timer_, &QTimer::timeout, this, [this] { SetStatus(Stuck); });
}

void Plugin::SetBroken(const QString& reason) {
  name_ = folder_name_;
  SetStatus(Broken, reason);
}

void Plugin::start() {
  if (status_ != Stopped) return;
  // Programs of plugins lie next to the core. This finds "lsl.exe" for "lsl".
  const QString program = QStandardPaths::findExecutable(
      executable_, {QCoreApplication::applicationDirPath()});
  if (program.isEmpty()) {
    SetStatus(Stopped, Problem("is missing"));
    return;
  }
  SetStatus(Running);
  process_.start(program, QStringList());
}

void Plugin::stop() {
  if (status_ != Running) return;
  SetStatus(Stopping);
  stop_timer_.start();
  // Closes the windows of the plugin like a click on X
  process_.terminate();
}

void Plugin::forceStop() {
  if (status_ == Stuck) process_.kill();
}

QString Plugin::ReadJson(const QDir& folder) {
  QFile file(folder.filePath("plugin.json"));
  if (!file.exists()) return "plugin.json is missing";
  if (!file.open(QIODevice::ReadOnly)) return "plugin.json cannot be read";

  const QByteArray text = file.readAll();
  QJsonParseError result;
  const QJsonObject json = QJsonDocument::fromJson(text, &result).object();
  if (result.error != QJsonParseError::NoError) {
    const auto line = text.left(result.offset).count('\n') + 1;
    return QString("plugin.json is not valid, line %1").arg(line);
  }

  for (const char* field : {"id", "name", "version", "executable", "restart"}) {
    if (json[field].toString().isEmpty()) {
      return QString("plugin.json has no \"%1\"").arg(field);
    }
  }
  const QString restart = json["restart"].toString();
  if (restart != "auto" && restart != "manual") {
    return "\"restart\" must be auto or manual";
  }

  id_ = json["id"].toString();
  name_ = json["name"].toString();
  executable_ = json["executable"].toString();
  return {};
}

QString Plugin::Problem(const char* what) const {
  return QString("Program \"%1\" %2").arg(executable_, what);
}

void Plugin::OnFinished(int exit_code, QProcess::ExitStatus exit_status) {
  stop_timer_.stop();
  const bool failed = exit_code != 0 || exit_status == QProcess::CrashExit;
  // After Stop it does not matter how the program ended.
  SetStatus(Stopped, status_ == Running && failed ? "Crashed" : "");
}

void Plugin::SetStatus(Status status, const QString& error) {
  status_ = status;
  error_ = error;
  emit statusChanged();
}

}  // namespace yggdrasil
