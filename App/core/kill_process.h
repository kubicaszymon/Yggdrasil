#ifndef YGGDRASIL_CORE_KILL_PROCESS_H_
#define YGGDRASIL_CORE_KILL_PROCESS_H_

#include <QtTypes>

namespace yggdrasil {

// Ends at once a process that this core did not start. QProcess can do it only
// with its own process.
void KillProcess(qint64 id);

}  // namespace yggdrasil

#endif  // YGGDRASIL_CORE_KILL_PROCESS_H_
