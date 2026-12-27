#include "common/core_connection.h"

#include <QCoreApplication>
#include <QHostAddress>
#include <QMetaMethod>
#include <QStringList>
#include <QtLogging>

#include "common/messages.h"

#ifdef Q_OS_WIN
#include <windows.h>
// After windows.h
#include <werapi.h>
#endif

namespace yggdrasil {

namespace {

// The core starts a plugin with "--core-port 45700 --started-by-core", and with
// "--restarted" when it starts it again by itself.
quint16 CorePort() {
  const QStringList arguments = QCoreApplication::arguments();
  const auto index = arguments.indexOf("--core-port");
  if (index < 0) return kDefaultPort;  // started by hand
  return arguments.value(index + 1).toUShort();
}

bool StartedByCore() {
  return QCoreApplication::arguments().contains("--started-by-core");
}

}  // namespace

CoreConnection::CoreConnection(const QString& id, QObject* parent)
    : QObject(parent), id_(id), port_(CorePort()) {
  // Shows qDebug() in the console of CLion.
  qputenv("QT_FORCE_STDERR_LOGGING", "1");
#ifdef Q_OS_WIN
  // After a crash the process must end at once, not wait until the user closes
  // the window of Windows. Crash reports are still made.
  WerSetFlags(WER_FAULT_REPORTING_NO_UI);
#endif

  connect(&socket_, &QTcpSocket::connected, this, [this] {
    WriteMessage(&socket_, {{"type", "register"},
                            {"id", id_},
                            {"processId", QCoreApplication::applicationPid()},
                            {"startedByCore", StartedByCore()},
                            {"port", plugin_port_}});
  });
  connect(&socket_, &QTcpSocket::readyRead, this,
          &CoreConnection::ReadMessages);
  // Without this message the core would think that the plugin has crashed.
  connect(qApp, &QCoreApplication::aboutToQuit, this, [this] {
    WriteMessage(&socket_, {{"type", "closing"}});
    socket_.flush();
  });

  connect(&timer_, &QTimer::timeout, this, &CoreConnection::OnTimer);
  timer_.start(kAliveInterval);
  OnTimer();
}

bool CoreConnection::restarted() const {
  return QCoreApplication::arguments().contains("--restarted");
}

void CoreConnection::FindPlugin(const QString& id) {
  WriteMessage(&socket_, {{"type", "where is"}, {"plugin", id}});
}

void CoreConnection::OnTimer() {
  if (socket_.state() == QTcpSocket::ConnectedState) {
    WriteMessage(&socket_, {{"type", "alive"}});
  } else if (socket_.state() == QTcpSocket::UnconnectedState) {
    socket_.connectToHost(QHostAddress::LocalHost, port_);
  }
}

void CoreConnection::ReadMessages() {
  while (socket_.canReadLine()) {
    const QJsonObject message = ReadMessage(&socket_);
    const QString type = message["type"].toString();
    if (type == "shut down") {
      if (isSignalConnected(
              QMetaMethod::fromSignal(&CoreConnection::shutDownRequested))) {
        emit shutDownRequested();
      } else {
        // First closes the windows like a click on X, so they can save data.
        QCoreApplication::quit();
      }
    } else if (type == "port") {
      const auto port = static_cast<quint16>(message["port"].toInt());
      if (port != 0) emit pluginFound(message["plugin"].toString(), port);
    } else if (type == "refused") {
      qCritical("The core refused this plugin: %s",
                qUtf8Printable(message["reason"].toString()));
      refused_ = true;
      QCoreApplication::exit(1);
    }
  }
}

}  // namespace yggdrasil
