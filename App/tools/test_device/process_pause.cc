#include "tools/test_device/process_pause.h"

#ifdef Q_OS_WIN
#include <windows.h>
// Needs windows.h first
#include <tlhelp32.h>
#else
#include <signal.h>
#endif

namespace yggdrasil {

void SetProcessPaused(qint64 id, bool paused) {
#ifdef Q_OS_WIN
  // Windows can only pause single threads, so take all threads of the process.
  const HANDLE threads = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
  THREADENTRY32 entry = {};
  entry.dwSize = sizeof(entry);
  for (BOOL found = Thread32First(threads, &entry); found;
       found = Thread32Next(threads, &entry)) {
    if (entry.th32OwnerProcessID != id) continue;
    const HANDLE thread =
        OpenThread(THREAD_SUSPEND_RESUME, FALSE, entry.th32ThreadID);
    if (thread == nullptr) continue;
    paused ? SuspendThread(thread) : ResumeThread(thread);
    CloseHandle(thread);
  }
  CloseHandle(threads);
#else
  kill(static_cast<pid_t>(id), paused ? SIGSTOP : SIGCONT);
#endif
}

void EndChildrenWithThisProcess() {
#ifdef Q_OS_WIN
  // Children belong to the same job. This handle is never closed here, so
  // Windows closes it with the process and then ends the whole job.
  const HANDLE job = CreateJobObjectW(nullptr, nullptr);
  JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits = {};
  limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
  SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits,
                          sizeof(limits));
  AssignProcessToJobObject(job, GetCurrentProcess());
#endif
}

}  // namespace yggdrasil
