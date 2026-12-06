#pragma once

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>
#include <QVariantMap>

// The settings a host picks for a room, with the defaults AMQ starts from. The server wants the complete settings
// object, so everything the form doesn't edit (hints, boss rules, genres…) is kept from the base it started with.
// The advanced settings refine the basic ones: song selection, song types, difficulty and guess time each follow
// the basic form until their advanced side is edited, and go back to it when the basic side is edited again.
class HostSettings {
public:
  struct Range {
    int from = 0;
    int to = 0;
    bool operator==(const Range &) const = default;
  };
  // Released between the first year's season and the last year's season (0 winter to 3 fall).
  struct Period {
    Range years;
    Range seasons;
    bool operator==(const Period &) const = default;
  };

  static constexpr int MinPlayers = 2;
  static constexpr int MaxPlayers = 40;
  static constexpr int MinSongs = 5;
  static constexpr int MaxSongs = 100;
  static constexpr int SongStep = 5;
  static constexpr int MaxTeamSize = 8;
  static constexpr int MinGuessSeconds = 5;
  static constexpr int MaxGuessSeconds = 60;
  static constexpr int MaxRoomNameLength = 20;
  static constexpr int MaxPercent = 100;
  static constexpr int FirstYear = 1924;
  static constexpr int LastSeason = 3;
  static constexpr int MinAnimeScore = 2;
  static constexpr int MinPlayerScore = 1;
  static constexpr int MaxScore = 10;

  // The last year AMQ's vintage filter offers.
  static int lastYear();

  static HostSettings defaults();
  // The editable part of a room's current settings, for the change-settings form.
  static HostSettings fromJson(const QJsonObject &settings);
  // The form QML edits, over the complete settings it carries, or over base when it carries none.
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

  // How many songs come from anime someone watched, didn't watch, or at random; they add up to the song count.
  bool selectionAdvanced = false;
  int watchedCount = 20;
  int unwatchedCount = 0;
  int randomWatchedCount = 0;
  // How many openings, endings and inserts, the rest drawn at random among the ticked types.
  bool typesAdvanced = false;
  int openingCount = 0;
  int endingCount = 0;
  int insertCount = 0;
  int randomTypeCount = 20;
  // The share of players who guess a song right, in percent.
  bool difficultyAdvanced = false;
  Range difficultyRange{0, MaxPercent};
  // The share of players who liked a song, in percent; the full range lets every song in.
  Range popularityRange{0, MaxPercent};
  bool guessRandom = false;
  Range guessRange{MinGuessSeconds, MaxGuessSeconds};
  // 1 start, 2 middle, 3 end of the song, unless a random point in the range is picked.
  int samplePoint = 1;
  bool samplePointRandom = true;
  Range sampleRange{0, MaxPercent};
  Period vintage{{FirstYear, lastYear()}, {0, LastSeason}};
  // When the list has periods, songs come only from them.
  QList<Period> periods;
  Range animeScore{MinAnimeScore, MaxScore};
  Range playerScore{MinPlayerScore, MaxScore};
  bool tv = true;
  bool movie = true;
  bool ova = true;
  bool ona = true;
  bool special = true;

private:
  void readAdvanced(const QJsonObject &settings);
  void writeAdvanced(QJsonObject &json) const;
  void followBasicForm();
  QVariantList periodsToVariant() const;

  QJsonObject m_base;
};
