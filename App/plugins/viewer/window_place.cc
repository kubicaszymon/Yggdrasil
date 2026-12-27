#include "plugins/viewer/window_place.h"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QRect>
#include <QScreen>
#include <chrono>

namespace yggdrasil {

namespace {

// Moving a window changes its place many times a second.
constexpr std::chrono::milliseconds kSaveDelay(500);

// In the middle of the screen, for a window that is not maximized
QRect DefaultPlace(const QScreen* screen) {
  const QRect area = screen->availableGeometry();
  QRect place(QPoint(), area.size() * 0.75);
  place.moveCenter(area.center());
  return place;
}

}  // namespace

WindowPlace::WindowPlace(QWindow* window, QObject* parent)
    : QObject(parent),
      window_(window),
      file_(QSettings::IniFormat, QSettings::UserScope, "Yggdrasil", "viewer") {
  timer_.setSingleShot(true);
  timer_.setInterval(kSaveDelay);
  connect(&timer_, &QTimer::timeout, this, &WindowPlace::Save);
  // The last change can be still waiting.
  connect(qApp, &QCoreApplication::aboutToQuit, this, [this] {
    if (timer_.isActive()) Save();
  });
}

void WindowPlace::ShowWindow() {
  QRect place = file_.value("place").toRect();
  QScreen* screen = QGuiApplication::screenAt(place.center());
  // The first start, or this screen is not connected any more
  if (place.isEmpty() || !screen) {
    screen = QGuiApplication::primaryScreen();
    place = DefaultPlace(screen);
  }
  window_->setScreen(screen);
  window_->setGeometry(place);
  if (file_.value("maximized", true).toBool()) {
    window_->showMaximized();
  } else {
    window_->showNormal();
  }

  const auto start_timer = [this] { timer_.start(); };
  connect(window_, &QWindow::xChanged, &timer_, start_timer);
  connect(window_, &QWindow::yChanged, &timer_, start_timer);
  connect(window_, &QWindow::widthChanged, &timer_, start_timer);
  connect(window_, &QWindow::heightChanged, &timer_, start_timer);
  connect(window_, &QWindow::windowStateChanged, &timer_, start_timer);
}

void WindowPlace::Save() {
  const Qt::WindowStates states = window_->windowStates();
  if (states & Qt::WindowMinimized) return;

  const bool maximized = states & Qt::WindowMaximized;
  file_.setValue("maximized", maximized);
  if (!maximized) {
    file_.setValue("place", window_->geometry());
    return;
  }
  // A maximized window keeps its normal place, unless it is on another screen.
  const QPoint normal = file_.value("place").toRect().center();
  if (QGuiApplication::screenAt(normal) != window_->screen()) {
    file_.setValue("place", DefaultPlace(window_->screen()));
  }
}

}  // namespace yggdrasil
