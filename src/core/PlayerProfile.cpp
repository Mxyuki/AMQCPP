#include "PlayerProfile.h"

#include <QJsonArray>
#include <QJsonValue>
#include <QUrl>

#include <algorithm>
#include <array>

namespace {

PlayerProfile::Stat statOf(const QJsonObject &json) {
  const QJsonValue value = json.value("value");
  return {value.isString() ? value.toString() : QString::number(value.toDouble(), 'f', 0),
          json.value("hidden").toBool()};
}

// AMQ's profile shows the badge in slot 1 big in the middle, slots 2 to 5 on its left and 6 to 9 on its right.
constexpr int CenterBadgeSlot = 1;
constexpr int FirstLeftSlot = 2;
constexpr int FirstRightSlot = 6;
constexpr int SideSlotCount = 4;

QVariantList sideBadges(const QList<PlayerProfile::Badge> &badges, int firstSlot) {
  QVariantList urls(SideSlotCount, QString());
  for (const PlayerProfile::Badge &badge : badges) {
    if (badge.slot >= firstSlot && badge.slot < firstSlot + SideSlotCount)
      urls[badge.slot - firstSlot] = Avatar::badgeUrl(badge.fileName).toString();
  }
  return urls;
}

QString centerBadge(const QList<PlayerProfile::Badge> &badges) {
  for (const PlayerProfile::Badge &badge : badges) {
    if (badge.slot == CenterBadgeSlot)
      return Avatar::badgeUrl(badge.fileName).toString();
  }
  return {};
}

struct ListSite {
  const char *name;
  const char *userUrl;
};

// By the list id the profile carries.
constexpr std::array<ListSite, 4> ListSites{{{"AniList", "https://anilist.co/user/"},
                                             {"Kitsu", "https://kitsu.app/users/"},
                                             {"MyAnimeList", "https://myanimelist.net/profile/"},
                                             {"AnimeOshi", "https://animeoshi.com/profile/"}}};

const ListSite *listSiteOf(int listId) {
  return listId >= 1 && listId <= static_cast<int>(ListSites.size()) ? &ListSites.at(listId - 1) : nullptr;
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
  const QJsonObject list = json.value("list").toObject();
  profile.listId = list.value("listId").toInt();
  profile.listUser = list.value("listUser").toString();
  profile.listUserUrl = list.value("listUserUrl").toString(profile.listUser);
  profile.avatar = Avatar::fromJson(json.value("avatar").toObject());
  for (const QJsonValue &badge : json.value("badges").toArray()) {
    const QJsonObject object = badge.toObject();
    profile.badges.append({object.value("fileName").toString(), object.value("slot").toInt()});
  }
  std::sort(profile.badges.begin(), profile.badges.end(),
            [](const Badge &left, const Badge &right) { return left.slot < right.slot; });
  return profile;
}

QString PlayerProfile::listName() const {
  const ListSite *site = listSiteOf(listId);
  return site ? QString::fromLatin1(site->name) : QString();
}

QString PlayerProfile::listUrl() const {
  const ListSite *site = listSiteOf(listId);
  if (!site || listUserUrl.isEmpty())
    return {};
  return QString::fromLatin1(site->userUrl) + QString::fromUtf8(QUrl::toPercentEncoding(listUserUrl));
}

QVariantMap PlayerProfile::toVariantMap() const {
  return {{"name", name},
          {"originalName", originalName},
          {"level", level},
          {"creationDate", statToVariant(creationDate)},
          {"songCount", statToVariant(songCount)},
          {"guessPercent", statToVariant(guessPercent)},
          {"listUser", listUser},
          {"listName", listName()},
          {"listUrl", listUrl()},
          {"avatarUrl", avatar.headUrl()},
          {"hasBadges", !badges.isEmpty()},
          {"centerBadge", centerBadge(badges)},
          {"leftBadges", sideBadges(badges, FirstLeftSlot)},
          {"rightBadges", sideBadges(badges, FirstRightSlot)}};
}
