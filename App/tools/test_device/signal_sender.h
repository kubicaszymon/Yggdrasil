#ifndef YGGDRASIL_TOOLS_TEST_DEVICE_SIGNAL_SENDER_H_
#define YGGDRASIL_TOOLS_TEST_DEVICE_SIGNAL_SENDER_H_

#include <QStringList>

namespace yggdrasil {

// First argument of the second copy of this program
constexpr char kSendSignal[] = "send-signal";

// The second copy sends an artificial EEG to LSL, until the first one ends.
// The arguments come from Device::Start().
int SendSignal(const QStringList& arguments);

}  // namespace yggdrasil

#endif  // YGGDRASIL_TOOLS_TEST_DEVICE_SIGNAL_SENDER_H_
