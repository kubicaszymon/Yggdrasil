#include "plugins/viewer/stream_text.h"

#include <QStringList>
#include <chrono>

namespace yggdrasil {
namespace {

constexpr std::chrono::milliseconds kUpdateInterval(200);

}  // namespace

StreamText::StreamText(const AcquisitionConnection* acquisition,
                       QObject* parent)
    : QObject(parent), acquisition_(acquisition) {
  connect(acquisition_, &AcquisitionConnection::streamStarted, this,
          [this](const QString& id, const StreamDescription& description) {
            streams_[id].description = description;
          });
  connect(acquisition_, &AcquisitionConnection::clockMeasured, this,
          [this](const QString& id, const ClockDifference& clock) {
            streams_[id].clock = clock;
          });
  connect(acquisition_, &AcquisitionConnection::gapFound, this,
          [this](const QString& id, const Gap& gap) {
            ++streams_[id].gaps;
            streams_[id].missing += gap.missing;
          });
  connect(acquisition_, &AcquisitionConnection::samplesReceived, this,
          [this](const QString& id, const Samples& samples) {
            streams_[id].received += samples.times.size();
            streams_[id].last = samples.first + samples.times.size() - 1;
          });
  connect(acquisition_, &AcquisitionConnection::samplesMissed, this,
          [this](const QString& id, qint64 count) {
            streams_[id].missed += count;
          });
  connect(acquisition_, &AcquisitionConnection::streamEnded, this,
          [this](const QString& id) { streams_.remove(id); });
  connect(&timer_, &QTimer::timeout, this, &StreamText::changed);
  timer_.start(kUpdateInterval);
}

QString StreamText::text() const {
  QStringList texts;
  for (const DataSource& source : acquisition_->sources()) {
    const auto found = streams_.find(source.stream);
    if (found == streams_.end()) {
      texts.append(source.name + "\nNo data yet");
      continue;
    }
    const Stream& stream = *found;
    const StreamDescription& description = stream.description;
    const QString rate = description.rate == 0
                             ? "irregular"
                             : QString::number(description.rate) + " Hz";
    QStringList lines{
        source.name,
        QString("%1, %2 channels, %3")
            .arg(rate)
            .arg(description.channel_count)
            .arg(description.format),
        QString("Received samples: %1, the last one has the number %2")
            .arg(stream.received)
            .arg(stream.last),
        QString("Gaps: %1, missing samples: %2")
            .arg(stream.gaps)
            .arg(stream.missing, 0, 'f', 0),
        QString("Lost between Acquisition and Display: %1").arg(stream.missed)};
    if (stream.clock) {
      lines.append(QString("Difference of the clocks: %1 ms, error up to %2 ms")
                       .arg(stream.clock->difference * 1000, 0, 'f', 3)
                       .arg(stream.clock->uncertainty * 1000, 0, 'f', 3));
    }
    texts.append(lines.join('\n'));
  }
  return texts.join("\n\n");
}

}  // namespace yggdrasil
