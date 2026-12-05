#pragma once

#include <QJsonObject>
#include <QString>
#include <QStringList>

#include "Avatar.h"

// A quiz room as listed by the room browser, kept up to date by "Room Change" messages.
struct Room {
  enum class Mode { Standard, Community, BattleRoyale, Hint, LastManStanding, QuickDraw, BossFight, Awards };
  enum class ChangeResult { Updated, Removed };

  struct SongKinds {
    bool openings = false;
    bool endings = false;
    bool inserts = false;
  };

  struct Difficulty {
    bool isRange = false;
    int low = 0;
    int high = 100;
    QStringList levels;
    bool allLevels = false;
  };

  int id = 0;
  QString name;
  QString host;
  Avatar hostAvatar;
  Mode mode = Mode::Standard;
  int capacity = 0;
  int songCount = 0;
  int songsLeft = 0;
  QString guessTime;
  bool isPrivate = false;
  bool inLobby = true;
  QStringList players;
  QStringList spectators;
  QStringList friends;
  QJsonObject settings;
  int teamSize = 1;

  int playerCount = 0;
  int spectatorCount = 0;

  static Room fromJson(const QJsonObject &json);
  static QString modeId(Mode mode);

  SongKinds songKinds() const;
  Difficulty difficulty() const;
  bool isFull() const { return playerCount >= capacity; }
  bool hasPerson(const QString &name) const { return players.contains(name) || spectators.contains(name); }
  bool canJoin() const { return inLobby && !isFull(); }
  ChangeResult applyChange(const QJsonObject &payload);

private:
  void applySettings(const QJsonObject &settings);
  void applyPlayerChange(const QJsonObject &payload);
  void applySpectatorChange(const QJsonObject &payload);

  QString m_gameMode;
  int m_scoreType = 0;
  int m_showSelection = 0;
};
