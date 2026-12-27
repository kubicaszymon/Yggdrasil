#include "plugins/acquisition/stream_memory.h"

#include <QUuid>
#include <algorithm>
#include <cmath>

#include "common/messages.h"

namespace yggdrasil {
namespace {

using Clock = std::chrono::steady_clock;

constexpr std::chrono::minutes kMemoryTime(1);

// Samples that came together, for example after a break in the network, are
// divided into messages of this size.
constexpr qsizetype kMessageSize = 256 * 1024;

// The measured difference of the same clocks never changes so much at once.
constexpr double kOtherClock = 1;

}  // namespace

StreamMemory::StreamMemory(const StreamDescription& description)
    : id_(QUuid::createUuid().toString(QUuid::WithoutBraces)),
      description_(description) {}

bool StreamMemory::expired() const {
  return ended_ && messages_.last().time < Clock::now() - kMemoryTime;
}

void StreamMemory::Continue(const std::optional<ClockDifference>& clock) {
  // The clock of a computer starts from zero when it is switched on. The time
  // of the last sample is changed to the new clock, so the gap is right.
  if (clock && clock_ &&
      std::abs(clock->difference - clock_->difference) > kOtherClock) {
    last_time_ += clock_->difference - clock->difference;
  }
  clock_.reset();
}

void StreamMemory::AddClock(const ClockDifference& clock) {
  clock_ = clock;
  Add({{"type", "clock"},
       {"time", clock.time},
       {"difference", clock.difference},
       {"uncertainty", clock.uncertainty}});
}

void StreamMemory::AddSample(double time, const QByteArray& values) {
  // LSL does not tell about lost samples, only the time shows them. The rate of
  // events is 0, so they have no gaps.
  const double steps = std::round((time - last_time_) * description_.rate);
  if (steps > 1) {
    Flush();
    Add({{"type", "gap"},
         {"from", last_time_},
         {"to", time},
         {"missing", steps - 1}});
  }
  last_time_ = time;
  times_.append(reinterpret_cast<const char*>(&time), sizeof(time));
  values_.append(values);
  if (values_.size() >= kMessageSize) Flush();
}

void StreamMemory::Flush() {
  const qint64 count = times_.size() / sizeof(double);
  if (count == 0) return;
  Add({{"type", "samples"},
       {"first", count_},
       {"count", count},
       {"bytes", times_.size() + values_.size()}},
      count, times_ + values_);
  count_ += count;
  // Unlike clear(), it keeps the room for the next ones.
  times_.resize(0);
  values_.resize(0);
}

void StreamMemory::End(const QString& next) {
  ended_ = true;
  Add({{"type", "ended"}, {"next", next}});
}

qint64 StreamMemory::Find(qint64 sample) const {
  const auto message = std::find_if(
      messages_.begin(), messages_.end(), [sample](const Message& message) {
        return message.first >= sample ||
               message.first + message.count > sample;
      });
  // When something before it was removed, Read() begins with the clock.
  if (message == messages_.begin()) return -1;
  return removed_ + (message - messages_.begin());
}

QByteArray StreamMemory::Read(qint64* place) const {
  if (*place < removed_) {
    *place = removed_;
    if (!removed_clock_.isEmpty()) return removed_clock_;
  }
  const qint64 index = *place - removed_;
  if (index == messages_.size()) return {};
  ++*place;
  return messages_[index].data;
}

void StreamMemory::Add(QJsonObject message, qint64 count,
                       const QByteArray& bytes) {
  message["stream"] = id_;
  const bool clock = message["type"].toString() == "clock";
  const Clock::time_point now = Clock::now();
  messages_.append({now, count_, count, clock, ToLine(message) + bytes});
  while (messages_.first().time < now - kMemoryTime) {
    const Message removed = messages_.takeFirst();
    ++removed_;
    if (removed.clock) removed_clock_ = removed.data;
  }
  emit added();
}

}  // namespace yggdrasil
