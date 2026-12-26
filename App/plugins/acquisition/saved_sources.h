#ifndef YGGDRASIL_PLUGINS_ACQUISITION_SAVED_SOURCES_H_
#define YGGDRASIL_PLUGINS_ACQUISITION_SAVED_SOURCES_H_

#include <QJsonArray>
#include <QObject>
#include <QTimer>

#include "plugins/acquisition/settings_file.h"
#include "plugins/acquisition/source_finder.h"

namespace yggdrasil {

// Keeps the sources in use on the disk. When the plugin starts again after a
// crash, it goes on with them.
class SavedSources : public QObject {
  Q_OBJECT

 public:
  // Gives the finder the sources from before the crash.
  explicit SavedSources(SourceFinder* finder, QObject* parent = nullptr);

  // The plugin ends normally, so its next start is empty.
  void Remove();

 private:
  // Empty when there was no crash or it was too long ago
  QJsonArray Take();
  void OnChange();
  void Write();

  SourceFinder* finder_;
  SettingsFile file_;
  // What is in the file
  QJsonArray sources_;
  // The first seconds after a return. A crash in this time can come from one of
  // the sources, so they are not in the file yet.
  bool trial_ = false;
  // Until the next regular writing
  QTimer timer_;
};

}  // namespace yggdrasil

#endif  // YGGDRASIL_PLUGINS_ACQUISITION_SAVED_SOURCES_H_
