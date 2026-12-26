#include "tools/test_device/signal_sender.h"

#include <lsl_cpp.h>

#include <QString>
#include <QtMath>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>

namespace yggdrasil {
namespace {

// Samples are sent in groups, about 50 times per second.
constexpr std::chrono::milliseconds kGroupTime(20);

// In microvolts
constexpr double kAmplitude = 50;

// A float cannot count much further.
constexpr qint64 kCountLimit = 1000000;

// Every channel has a name, a unit and a type, like in other EEG streams.
void AddChannel(lsl::xml_element channels, const QString& name,
                const std::string& unit, const std::string& type) {
  channels.append_child("channel")
      .append_child_value("label", name.toStdString())
      .append_child_value("unit", unit)
      .append_child_value("type", type);
}

}  // namespace

int SendSignal(const QStringList& arguments) {
  const std::string name = arguments[2].toStdString();
  const std::string source_id = arguments[3].toStdString();
  const int rate = arguments[4].toInt();
  const QStringList channels = arguments.mid(5);

  // The last channel counts the samples, so a missing one is seen at once.
  lsl::stream_info info(name, "EEG", static_cast<int>(channels.size()) + 1,
                        rate, lsl::cf_float32, source_id);
  const lsl::xml_element descriptions = info.desc().append_child("channels");
  for (const QString& channel : channels) {
    AddChannel(descriptions, channel, "microvolts",
               channel.startsWith("Aux") ? "AUX" : "EEG");
  }
  AddChannel(descriptions, "Events", "count", "Events");

  lsl::stream_outlet outlet(info);
  // The first copy waits for this line.
  std::puts("streaming");
  std::fflush(stdout);

  // The input closes when the first copy ends, also when it crashes.
  std::atomic<bool> silent = std::getchar() == kSilence;
  std::atomic<bool> ended = false;
  std::thread input([&silent, &ended] {
    for (int c = std::getchar(); c != EOF; c = std::getchar()) {
      silent = c == kSilence;
    }
    ended = true;
  });

  const double start = lsl::local_clock();
  std::vector<float> sample(channels.size() + 1);
  qint64 count = 0;
  while (!ended) {
    std::this_thread::sleep_for(kGroupTime);
    // The clock says how many, so no sample is lost when this copy is paused.
    const auto due = static_cast<qint64>((lsl::local_clock() - start) * rate);
    // Samples that are missing now do not come later.
    if (silent) count = due;
    for (; count < due; ++count) {
      const double time = static_cast<double>(count) / rate;
      // A sine of 1 Hz, 2 Hz, 3 Hz...
      for (int i = 0; i < channels.size(); ++i) {
        sample[i] = static_cast<float>(kAmplitude *
                                       std::sin(2 * M_PI * (i + 1) * time));
      }
      sample.back() = static_cast<float>(count % kCountLimit);
      outlet.push_sample(sample, start + time, count + 1 == due);
    }
  }
  input.join();
  return 0;
}

}  // namespace yggdrasil
