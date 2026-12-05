#pragma once

#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QVariantMap>

// The settings a host picks for a room, with the defaults AMQ starts from. The server wants the complete settings
// object, so everything the form doesn't edit (hints, boss rules, filters…) is kept from the base it started with.
class HostSettings {
public:
  static constexpr int MinPlayers = 2;
  static constexpr int MaxPlayers = 40;
  static constexpr int MinSongs = 5;
  static constexpr int MaxSongs = 100;
  static constexpr int SongStep = 5;
  static constexpr int MaxTeamSize = 8;
  static constexpr int MinGuessSeconds = 5;
  static constexpr int MaxGuessSeconds = 60;
  static constexpr int MaxRoomNameLength = 20;

  static HostSettings defaults();
  // The editable part of a room's current settings, for the change-settings form.
  static HostSettings fromJson(const QJsonObject &settings);
  static HostSettings fromVariant(const QVariantMap &form, const HostSettings &base);

  QVariantMap toVariant() const;
  // Field name to message; empty when the settings can be sent.
  QVariantMap validate() const;
  // The complete settings object for "host room".
  QJsonObject toJson() const;
  // Only what differs from the settings a room already has, for "change game settings".
  QJsonObject changesFrom(const QJsonObject &current) const;

  QString roomName;
  bool isPrivate = false;
  QString password;
  bool solo = false;
  int roomSize = 8;
  int numberOfSongs = 20;
  int teamSize = 1;
  int guessSeconds = 20;
  bool openings = true;
  bool endings = true;
  bool inserts = false;
  int songSelection = 3;
  QStringList difficulty;
  int scoreType = 1;
  int answeringMode = 1;
  int lives = 5;
  bool skipGuessing = true;
  bool skipReplay = true;
  bool queueing = true;
  bool duplicates = true;
  bool rebroadcastSongs = true;
  bool dubSongs = false;
  bool fullSongRange = false;
  bool quizJoin = true;

private:
  QJsonObject m_base;
};
