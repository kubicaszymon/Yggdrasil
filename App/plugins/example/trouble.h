#ifndef YGGDRASIL_PLUGINS_EXAMPLE_TROUBLE_H_
#define YGGDRASIL_PLUGINS_EXAMPLE_TROUBLE_H_

#include <QObject>
#include <QThread>
#include <QtQmlIntegration>

namespace yggdrasil {

// Breaks the plugin on purpose, to see what the core does then.
class Trouble : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_SINGLETON

 public:
  // The window stops reacting, also to a request to close.
  Q_INVOKABLE static void hang() {
    for (;;) QThread::sleep(1);
  }

  // Writing to a wrong address in memory ends the program.
  Q_INVOKABLE static void crash() { *static_cast<volatile int*>(nullptr) = 0; }
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_EXAMPLE_TROUBLE_H_
