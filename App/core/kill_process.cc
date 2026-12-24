#include "core/kill_process.h"

#ifdef Q_OS_WIN
#include <windows.h>
#else
#include <signal.h>
#endif

namespace yggdrasil {

void KillProcess(qint64 id) {
  if (id <= 0) return;
#ifdef Q_OS_WIN
  const HANDLE process =
      OpenProcess(PROCESS_TERMINATE, FALSE, static_cast<DWORD>(id));
  if (process == nullptr) return;
  TerminateProcess(process, 1);
  CloseHandle(process);
#else
  kill(static_cast<pid_t>(id), SIGKILL);
#endif
}

}  // namespace yggdrasil
