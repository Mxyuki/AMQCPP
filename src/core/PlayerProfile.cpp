#include "PlayerProfile.h"

#include <QJsonArray>
#include <QJsonValue>
#include <QUrl>

#include <algorithm>

namespace {

PlayerProfile::Stat statOf(const QJsonObject &json) {
  const QJsonValue value = json.value("value");
  return {value.isString() ? value.toString() : QString::number(value.toDouble(), 'f', 0),
          json.value("hidden").toBool()};
}

QVariantMap statToVariant(const PlayerProfile::Stat &stat) {
  return {{"value", stat.value}, {"hidden", stat.hidden}};
}

}  // namespace

PlayerProfile PlayerProfile::fromJson(const QJsonObject &json) {
  PlayerProfile profile;
  profile.name = json.value("name").toString();
  profile.originalName = json.value("originalName").toString();
  profile.level = json.value("level").toInt();
  profile.creationDate = statOf(json.value("creationDate").toObject());
  profile.songCount = statOf(json.value("songCount").toObject());
  profile.guessPercent = statOf(json.value("guessPercent").toObject());
  profile.listUser = json.value("list").toObject().value("listUser").toString();
  profile.avatar = Avatar::fromJson(json.value("avatar").toObject());
  for (const QJsonValue &badge : json.value("badges").toArray()) {
    const QJsonObject object = badge.toObject();
    profile.badges.append({object.value("fileName").toString(), object.value("slot").toInt()});
  }
  std::sort(profile.badges.begin(), profile.badges.end(),
            [](const Badge &left, const Badge &right) { return left.slot < right.slot; });
  return profile;
}

QVariantMap PlayerProfile::toVariantMap() const {
  QVariantList badgeUrls;
  for (const Badge &badge : badges)
    badgeUrls.append(Avatar::badgeUrl(badge.fileName));
  return {{"name", name},
          {"originalName", originalName},
          {"level", level},
          {"creationDate", statToVariant(creationDate)},
          {"songCount", statToVariant(songCount)},
          {"guessPercent", statToVariant(guessPercent)},
          {"listUser", listUser},
          {"avatarUrl", avatar.headUrl()},
          {"badges", badgeUrls}};
}
