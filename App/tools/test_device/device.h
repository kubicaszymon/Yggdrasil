#ifndef YGGDRASIL_TOOLS_TEST_DEVICE_DEVICE_H_
#define YGGDRASIL_TOOLS_TEST_DEVICE_DEVICE_H_

#include <QJsonObject>
#include <QString>

namespace yggdrasil {

// What the amplifier says about itself: its name, its state and what can be
// set. Acquisition builds its form from it.
QJsonObject DescribeDevice(const QString& name);

}  // namespace yggdrasil

#endif  // YGGDRASIL_TOOLS_TEST_DEVICE_DEVICE_H_
