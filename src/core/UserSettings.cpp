#include "UserSettings.h"

#include <QJsonValue>

namespace {

struct SiteKeys {
  const char *listType;
  const char *nameKey;
  const char *dateKey;
};

// The login payload names each site's account and last sync; later syncs arrive as "<dateKey> update".
constexpr std::array<SiteKeys, UserSettings::SiteCount> Sites{{
    {"MAL", "malName", "malLastUpdate"},
    {"ANILIST", "aniList", "aniListLastUpdate"},
    {"KITSU", "kitsu", "kitsuLastUpdate"},
    {"ANIME_OSHI", "animeOshi", "animeOshiLastUpdate"},
}};

struct StatusKeys {
  const char *settingKey;
  const char *commandName;
};

constexpr std::array<StatusKeys, UserSettings::StatusCount> Statuses{{
    {"useWatched", "watching"},
    {"useCompleted", "completed"},
    {"useOnHold", "on hold"},
    {"useDropped", "dropped"},
    {"usePlanning", "planning"},
}};

constexpr auto StatusCommandPrefix = "update use list entry ";
constexpr auto DateEventSuffix = " update";
constexpr QChar TimeSeparator = QLatin1Char('T');

// AMQ sends these flags as 1 and 0, and as true and false once changed.
bool flagOf(const QJsonValue &value) {
  return value.isBool() ? value.toBool() : value.toInt() != 0;
}

}  // namespace

UserSettings UserSettings::fromLogin(const QJsonObject &login) {
  UserSettings result;
  const QJsonObject settings = login.value("settings").toObject();
  result.autoSkipGuess = flagOf(settings.value("voteSkipGuess"));
  result.autoSkipReplay = flagOf(settings.value("voteSkipReplay"));
  for (int site = 0; site < SiteCount; ++site) {
    result.lists[site] = {login.value(QLatin1String(Sites[site].nameKey)).toString(),
                          dateOnly(login.value(QLatin1String(Sites[site].dateKey)).toString())};
  }
  for (int status = 0; status < StatusCount; ++status)
    result.statuses[status] = flagOf(settings.value(QLatin1String(Statuses[status].settingKey)));
  return result;
}

QString UserSettings::listType(Site site) {
  return QString::fromLatin1(Sites[static_cast<int>(site)].listType);
}

QString UserSettings::statusCommand(Status status) {
  return QString::fromLatin1(StatusCommandPrefix) +
         QString::fromLatin1(Statuses[static_cast<int>(status)].commandName);
}

int UserSettings::siteOfDateEvent(const QString &event) {
  for (int site = 0; site < SiteCount; ++site) {
    if (event == QLatin1String(Sites[site].dateKey) + QLatin1String(DateEventSuffix))
      return site;
  }
  return -1;
}

QString UserSettings::dateOnly(const QString &timestamp) {
  return timestamp.section(TimeSeparator, 0, 0);
}
