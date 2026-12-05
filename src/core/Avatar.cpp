#include "Avatar.h"

#include <QJsonValue>
#include <QStringList>

namespace {

constexpr auto CdnRoot = "https://animemusicquiz.com/cdn/v1";
constexpr auto AvatarFolder = "avatars";
constexpr auto BadgeFolder = "badges";
constexpr auto HeadFile = "Head.webp";
constexpr auto AnimatedColor = "Animated";
constexpr auto InactiveOptionPrefix = "No ";
constexpr int HeadSize = 150;
constexpr int BadgeSize = 100;

QUrl buildUrl(const QStringList &segments) {
  QByteArray path = CdnRoot;
  for (const QString &segment : segments)
    path += '/' + QUrl::toPercentEncoding(segment);
  return QUrl::fromEncoded(path);
}

QString sizeFolder(int size) {
  return QStringLiteral("%1px").arg(size);
}

// The server writes the option flag as 1/0 in friend lists and as true/false in room lists.
bool isOn(const QJsonValue &value) {
  return value.isBool() ? value.toBool() : value.toInt() != 0;
}

}  // namespace

Avatar Avatar::fromJson(const QJsonObject &json) {
  Avatar avatar;
  avatar.avatarName = json.value("avatarName").toString();
  avatar.outfitName = json.value("outfitName").toString();
  avatar.optionName = json.value("optionName").toString();
  avatar.colorName = json.value("colorName").toString();
  avatar.optionActive = isOn(json.value("optionActive"));
  return avatar;
}

// Animated avatars are Spine animations with no still head on the server, so they get the letter badge instead.
QUrl Avatar::headUrl() const {
  if (!isValid() || colorName == QLatin1String(AnimatedColor))
    return {};
  const QString option = optionActive ? optionName : QString::fromLatin1(InactiveOptionPrefix) + optionName;
  return buildUrl({QString::fromLatin1(AvatarFolder), avatarName, outfitName, option, colorName,
                   sizeFolder(HeadSize), QString::fromLatin1(HeadFile)});
}

QUrl Avatar::badgeUrl(const QString &fileName) {
  return buildUrl({QString::fromLatin1(BadgeFolder), sizeFolder(BadgeSize), fileName});
}
