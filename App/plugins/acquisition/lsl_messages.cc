#include "plugins/acquisition/lsl_messages.h"

#include <QHash>
#include <QXmlStreamReader>

namespace yggdrasil {

namespace {

// Every answer starts with the id of the question.
constexpr char kQuestionId[] = "yggdrasil";

}  // namespace

QByteArray MakeLslQuestion(quint16 answer_port) {
  // The second line says who should answer. All streams have this session,
  // unless somebody changed it in the settings of LSL.
  return "LSL:shortinfo\r\nsession_id='default'\r\n" +
         QByteArray::number(answer_port) + " " + kQuestionId + "\r\n";
}

std::optional<LslAnswer> ReadLslAnswer(const QByteArray& packet) {
  const QByteArray start = QByteArray(kQuestionId) + "\r\n";
  if (!packet.startsWith(start)) return {};
  // The rest is XML. A wrong letter must not hide the whole stream, so it is
  // changed to text first.
  return ReadLslDescription(QString::fromUtf8(packet.mid(start.size())));
}

std::optional<LslAnswer> ReadLslDescription(const QString& description) {
  QXmlStreamReader xml(description);
  QHash<QString, QString> fields;
  xml.readNextStartElement();
  while (xml.readNextStartElement()) {
    const QString name = xml.name().toString();
    fields[name] = xml.readElementText(QXmlStreamReader::SkipChildElements);
  }
  const LslAnswer answer{fields["uid"],
                         fields["name"],
                         fields["type"],
                         fields["source_id"],
                         fields["hostname"],
                         fields["nominal_srate"].toDouble(),
                         fields["channel_count"].toInt(),
                         fields["v4service_port"].toUShort(),
                         description};
  if (xml.hasError() || answer.uid.isEmpty() || answer.port == 0) return {};
  return answer;
}

}  // namespace yggdrasil
