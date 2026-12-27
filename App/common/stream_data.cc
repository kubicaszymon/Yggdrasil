#include "common/stream_data.h"

#include <QJsonArray>
#include <QStringView>
#include <QVariant>
#include <tuple>

namespace yggdrasil {
namespace {

// The last part of the XML, written by the program that sends the stream. What
// is before it is also in the other fields or new after every start.
QStringView Details(const StreamDescription& stream) {
  return QStringView(stream.xml).mid(stream.xml.indexOf("<desc"));
}

}  // namespace

bool operator==(const StreamDescription& a, const StreamDescription& b) {
  return std::tie(a.rate, a.channel_count, a.format, a.names, a.units,
                  a.types) == std::tie(b.rate, b.channel_count, b.format,
                                       b.names, b.units, b.types) &&
         Details(a) == Details(b);
}

QJsonObject ToJson(const StreamDescription& stream) {
  return {{"rate", stream.rate},
          {"channelCount", stream.channel_count},
          {"format", stream.format},
          {"names", QJsonArray::fromStringList(stream.names)},
          {"units", QJsonArray::fromStringList(stream.units)},
          {"types", QJsonArray::fromStringList(stream.types)},
          {"xml", stream.xml}};
}

StreamDescription ReadStreamDescription(const QJsonValue& json) {
  StreamDescription stream;
  stream.rate = json["rate"].toDouble();
  stream.channel_count = json["channelCount"].toInt();
  stream.format = json["format"].toString();
  stream.names = json["names"].toVariant().toStringList();
  stream.units = json["units"].toVariant().toStringList();
  stream.types = json["types"].toVariant().toStringList();
  stream.xml = json["xml"].toString();
  return stream;
}

}  // namespace yggdrasil
