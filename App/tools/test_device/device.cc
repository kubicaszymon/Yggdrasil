#include "tools/test_device/device.h"

#include <QJsonArray>

namespace yggdrasil {

QJsonObject DescribeDevice(const QString& name) {
  // The same names and order as in libperun32
  const QJsonArray electrodes = {"Fp1", "Fp2", "F7", "F3", "Fz", "F4",
                                 "F8",  "M1",  "T3", "C3", "Cz", "C4",
                                 "T4",  "M2",  "T5", "P3", "Pz", "P4",
                                 "T6",  "O1",  "O2", "A1", "A2", "AFz/GND"};
  QJsonArray channels = electrodes;
  for (int i = 1; i <= 8; ++i) channels.append(QString("Aux%1").arg(i));

  const QJsonObject rate_setting = {
      {"id", "rate"},
      {"name", "Sampling rate"},
      {"unit", "Hz"},
      {"kind", "one"},
      {"options", QJsonArray{500, 1000, 2000, 4000, 8000, 16000}},
      {"value", 1000}};
  const QJsonObject channels_setting = {{"id", "channels"},
                                        {"name", "Channels"},
                                        {"kind", "many"},
                                        {"options", channels},
                                        {"value", electrodes}};
  return {{"id", "eeg"},
          {"name", name},
          {"type", "EEG"},
          {"kind", "EEG amplifier"},
          {"state", "ready"},
          {"settings", QJsonArray{rate_setting, channels_setting}}};
}

}  // namespace yggdrasil
