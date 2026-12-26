#ifndef YGGDRASIL_TOOLS_TEST_DEVICE_PROCESS_PAUSE_H_
#define YGGDRASIL_TOOLS_TEST_DEVICE_PROCESS_PAUSE_H_

#include <QtTypes>

namespace yggdrasil {

// Pauses another process as a whole or lets it go on. Its connections stay
// open, so in the network it looks like a broken Wi-Fi.
void SetProcessPaused(qint64 id, bool paused);

// A paused process cannot see that this one has ended, for example after a
// crash. Windows would keep it and its .exe file could not be built again.
void EndChildrenWithThisProcess();

}  // namespace yggdrasil

#endif  // YGGDRASIL_TOOLS_TEST_DEVICE_PROCESS_PAUSE_H_
