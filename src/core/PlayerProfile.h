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
  QString listUser;
  Avatar avatar;
  QList<Badge> badges;

  static PlayerProfile fromJson(const QJsonObject &json);
  QVariantMap toVariantMap() const;
};
