#ifndef YGGDRASIL_CORE_LOG_H_
#define YGGDRASIL_CORE_LOG_H_

#include <QString>

namespace yggdrasil {

// Adds a line with the current time to core.log, which lies next to core.ini.
void WriteLog(const QString& text);

}  // namespace yggdrasil

#endif  // YGGDRASIL_CORE_LOG_H_
