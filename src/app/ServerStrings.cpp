#include "ServerStrings.h"

#include <QFile>

namespace {

constexpr auto StringsResource = ":/qt/qml/Amq/assets/server-strings.json";

ServerText loadStrings() {
  QFile file(QString::fromLatin1(StringsResource));
  return file.open(QIODevice::ReadOnly) ? ServerText::fromJson(file.readAll()) : ServerText();
}

}  // namespace

const ServerText &serverStrings() {
  static const ServerText strings = loadStrings();
  return strings;
}
