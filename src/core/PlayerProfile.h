#pragma once

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QVariantMap>

#include "Avatar.h"

// A player's public profile, as the "player profile" reply describes it.
struct PlayerProfile {
  struct Stat {
    QString value;
    bool hidden = false;
  };
  struct Badge {
    QString fileName;
    int slot = 0;
  };

  QString name;
  QString originalName;
  int level = 0;
  Stat creationDate;
  Stat songCount;
  Stat guessPercent;
  // The anime list shown on the profile: 1 AniList, 2 Kitsu, 3 MyAnimeList, 4 AnimeOshi.
  int listId = 0;
  QString listUser;
  QString listUserUrl;
  Avatar avatar;
  QList<Badge> badges;

  static PlayerProfile fromJson(const QJsonObject &json);
  QString listName() const;
  QString listUrl() const;
  QVariantMap toVariantMap() const;
};
