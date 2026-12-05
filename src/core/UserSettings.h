#pragma once

#include <QJsonObject>
#include <QString>

#include <array>

// The player's own AMQ options this client offers: the automatic skip votes, and the anime list the game draws
// songs from (one account per list site, and which of its watch statuses count).
struct UserSettings {
  enum class Site { MyAnimeList, AniList, Kitsu, AnimeOshi };
  enum class Status { Watching, Completed, OnHold, Dropped, Planning };
  static constexpr int SiteCount = 4;
  static constexpr int StatusCount = 5;

  struct ListAccount {
    QString username;
    QString lastUpdate;
  };

  static UserSettings fromLogin(const QJsonObject &login);
  // The listType the server expects in "update anime list".
  static QString listType(Site site);
  // The command that turns one watch status on or off.
  static QString statusCommand(Status status);
  // A "… LastUpdate update" event, or -1 when the event is not one.
  static int siteOfDateEvent(const QString &event);
  static QString dateOnly(const QString &timestamp);

  bool autoSkipGuess = false;
  bool autoSkipReplay = false;
  std::array<ListAccount, SiteCount> lists;
  std::array<bool, StatusCount> statuses{};
};
