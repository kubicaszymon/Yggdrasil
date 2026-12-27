#include "core/plugin.h"

#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QStandardPaths>
#include <QStringList>
#include <chrono>

#include "common/messages.h"
#include "core/kill_process.h"
#include "core/log.h"

namespace yggdrasil {

namespace {

using std::chrono::seconds;

constexpr seconds kStopLimit(10);
// After this time of work the earlier failures are forgotten.
constexpr seconds kGoodWork(60);

// 1, 2, 4 ... 60 s. A plugin that crashes at once does not keep the computer
// busy.
seconds RestartDelay(int failures) {
  return seconds(failures > 6 ? 60 : 1 << (failures - 1));
}

}  // namespace

Plugin::Plugin(const QDir& folder, quint16 core_port, QObject* parent)
    : QObject(parent), core_port_(core_port), folder_name_(folder.dirName()) {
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
              OnStartFailed("does not start");
            }
          });

  timer_.setSingleShot(true);
  connect(&timer_, &QTimer::timeout, this, &Plugin::OnTimeout);
}

bool Plugin::can_stop() const {
  return status_ == Starting || status_ == Running ||
         status_ == NotResponding || status_ == Restarting;
}

void Plugin::SetBroken(const QString& reason) {
  name_ = folder_name_;
  SetStatus(Broken, reason);
}

void Plugin::SetConnection(QTcpSocket* socket,
                           const QJsonObject& registration) {
  socket_ = socket;
  socket_->setParent(this);
  connect(socket_, &QTcpSocket::readyRead, this, &Plugin::ReadMessages);
  connect(socket_, &QTcpSocket::disconnected, this, &Plugin::OnDisconnected);
  process_id_ = registration["processId"].toInteger();
  port_ = static_cast<quint16>(registration["port"].toInt());
  own_process_ = process_id_ == process_.processId();
  by_hand_ = !registration["startedByCore"].toBool();
  if (status_ == Stopping || status_ == Stuck) {
    WriteMessage(socket_, {{"type", "shut down"}});
  } else {
    if (restarts_ > 0) Log("runs again");
    work_time_.start();
    SetStatus(Running);
  }
  // More messages could have come together with the first one.
  ReadMessages();
}

void Plugin::SendPort(const QString& plugin, quint16 port) {
  if (!connected()) return;
  WriteMessage(socket_, {{"type", "port"}, {"plugin", plugin}, {"port", port}});
}

void Plugin::start() {
  if (status_ == Stopped) Launch();
}

void Plugin::stop() {
  if (!can_stop()) return;
  if (status_ == Restarting) {
    SetStatus(Stopped);
    return;
  }
  SetStatus(Stopping);
  // A plugin that has not registered yet is asked in SetConnection().
  if (connected()) WriteMessage(socket_, {{"type", "shut down"}});
}

void Plugin::forceStop() {
  if (status_ == Stuck) Kill();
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
  options_ = new PluginOptions(id_, restart == "auto", this);
  connect(options_, &PluginOptions::changed, this, &Plugin::OnOptionsChanged);
  return {};
}

void Plugin::Launch() {
  by_hand_ = false;
  timed_out_ = false;
  // Programs of plugins lie next to the core. This finds "lsl.exe" for "lsl".
  const QString program = QStandardPaths::findExecutable(
      executable_, {QCoreApplication::applicationDirPath()});
  if (program.isEmpty()) {
    OnStartFailed("is missing");
    return;
  }
  SetStatus(Starting);
  QStringList arguments{"--core-port", QString::number(core_port_),
                        "--started-by-core"};
  if (restarts_ > 0) arguments.append("--restarted");
  process_.start(program, arguments);
}

void Plugin::Kill() {
  if (connected() && !own_process_) {
    KillProcess(process_id_);
  } else {
    process_.kill();
  }
}

bool Plugin::RestartAllowed() const {
  if (by_hand_) return false;
  if (timed_out_) return options_->restart_silent();
  const int max = options_->max_restarts();
  return options_->restart_crashed() && (max == 0 || failures_ <= max);
}

void Plugin::ReadMessages() {
  while (socket_->canReadLine()) {
    const QJsonObject message = ReadMessage(socket_);
    if (status_ != Running && status_ != NotResponding) continue;
    // Every message is a sign of life.
    if (status_ == NotResponding) {
      Log("responds again");
      SetStatus(Running);
    }
    timer_.start();
    if (work_time_.durationElapsed() > kGoodWork) failures_ = 0;
    const QString type = message["type"].toString();
    if (type == "closing") {
      SetStatus(Stopping);
    } else if (type == "where is") {
      emit portRequested(message["plugin"].toString());
    }
  }
}

void Plugin::DropConnection() {
  if (!connected()) return;
  socket_->disconnect(this);
  socket_->deleteLater();
  socket_ = nullptr;
  port_ = 0;
}

void Plugin::OnDisconnected() {
  DropConnection();
  // The end of a process started by the core is seen in OnFinished().
  if (process_.state() != QProcess::NotRunning) return;
  // A plugin that ends properly says before that it is closing.
  if (can_stop()) {
    OnCrash("crashed");
  } else {
    SetStatus(Stopped);
  }
}

void Plugin::OnFinished(int exit_code, QProcess::ExitStatus exit_status) {
  // This copy was refused, because another one is connected.
  if (connected() && !own_process_) return;
  DropConnection();
  const bool crashed = exit_code != 0 || exit_status == QProcess::CrashExit;
  // Force stop is not a crash.
  if (crashed && status_ != Stuck) {
    OnCrash(QString("crashed, exit code 0x%1")
                .arg(static_cast<quint32>(exit_code), 0, 16));
  } else {
    SetStatus(Stopped);
  }
}

void Plugin::OnStartFailed(const char* what) {
  const QString problem = QString("\"%1\" %2").arg(executable_, what);
  // A restart is tried again, e.g. the program is just being built.
  if (restarts_ > 0) {
    OnCrash(problem);
  } else {
    SetStatus(Stopped, problem);
  }
}

void Plugin::OnCrash(const QString& reason) {
  ++failures_;
  const QString text =
      timed_out_ ? "ended by force, because it did not respond" : reason;
  if (status_ != Stopping && RestartAllowed()) {
    const auto delay = RestartDelay(failures_).count();
    Log(text + QString(", starts again in %1 s").arg(delay));
    SetStatus(Restarting, timed_out_ ? "Restarting" : "Crashed, restarting");
  } else {
    Log(text);
    SetStatus(Stopped, "Crashed");
  }
}

void Plugin::OnTimeout() {
  switch (status_) {
    case Running:
      Log("does not respond");
      SetStatus(NotResponding, "Not responding");
      break;
    case Starting:
    case NotResponding:
      // It is started again when the process has really ended.
      timed_out_ = true;
      Kill();
      break;
    case Restarting:
      ++restarts_;
      Launch();
      break;
    case Stopping:
      SetStatus(Stuck);
      break;
    default:
      break;
  }
}

void Plugin::OnOptionsChanged() {
  if (status_ == Restarting && !RestartAllowed()) {
    SetStatus(Stopped, "Crashed");
  } else if (status_ == Starting || status_ == NotResponding) {
    StartTimer();
  }
}

void Plugin::SetStatus(Status status, const QString& error) {
  status_ = status;
  error_ = error;
  if (status == Stopped) {
    failures_ = 0;
    restarts_ = 0;
  }
  StartTimer();
  emit statusChanged();
}

void Plugin::StartTimer() {
  timer_.stop();
  switch (status_) {
    case Starting:
      if (options_->restart_silent()) {
        timer_.start(seconds(options_->max_silence()));
      }
      break;
    case Running:
      timer_.start(kSilenceLimit);
      break;
    case NotResponding:
      // It is already silent for kSilenceLimit.
      if (options_->restart_silent() && !by_hand_) {
        timer_.start(seconds(options_->max_silence()) - kSilenceLimit);
      }
      break;
    case Restarting:
      timer_.start(RestartDelay(failures_));
      break;
    case Stopping:
      timer_.start(kStopLimit);
      break;
    default:
      break;
  }
}

void Plugin::Log(const QString& text) const { WriteLog(name_ + ": " + text); }

}  // namespace yggdrasil
