#include "Avatar.h"

#include <QJsonValue>

#include "CdnImage.h"

namespace {

constexpr auto AnimatedColor = "Animated";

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
  avatar.animated = isOn(json.value("animated"));
  avatar.stillColorName = json.value("animatedHeadColorName").toString();
  avatar.sizeModifier = json.value("sizeModifier").toInt();
  return avatar;
}

bool Avatar::isAnimated() const {
  return animated || colorName == QLatin1String(AnimatedColor);
}

// An animated avatar without a still color has no picture on the server: it gets the letter badge instead.
QUrl Avatar::headUrl() const {
  if (!isValid() || pictureColor().isEmpty() || pictureColor() == QLatin1String(AnimatedColor))
    return {};
  return CdnImage::head(*this);
}

QUrl Avatar::badgeUrl(const QString &fileName) {
  return CdnImage::badge(fileName);
}
