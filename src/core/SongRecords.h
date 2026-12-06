#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QString>

#include "SongInfo.h"

// Every song the player has heard in a game, by AMQ song id: how often it played and was guessed, alone or
// with others, and the last answers given alone. Games with others count apart: their answers aren't only the
// player's own.
class SongRecords {
public:
  static constexpr int KeptAnswers = 5;

  struct Answer {
    QDateTime played;
    QString text;
    bool correct = false;
  };

  struct Tally {
    int plays = 0;
    int correct = 0;
  };

  // One song heard in a game.
  struct Play {
    SongInfo song;
    QString answer;
    bool correct = false;
    // The other players in the game: 0 alone.
    int others = 0;
    int listStatus = 0;
    QDateTime played;
  };

  struct Record {
    SongInfo song;
    Tally solo;
    Tally shared;
    // The fewest other players it was heard with; -1 before the first play.
    int fewestOthers = -1;
    int listStatus = 0;
    QDateTime lastPlayed;
    // Newest first, from games played alone.
    QList<Answer> answers;

    int recentCorrect() const;
    // Right answers among the kept ones, in percent; -1 without any.
    int recentRate() const;
    int totalPlays() const { return solo.plays + shared.plays; }
  };

  static SongRecords fromJson(const QByteArray &json);
  QByteArray toJson() const;
  // A song with what is known of the player's games on it, for the export.
  static QJsonObject exportSong(const SongInfo &song, const Record *record);
  static QByteArray exportList(const QList<QJsonObject> &songs);

  const QHash<int, Record> &records() const { return m_records; }
  const Record *find(int annSongId) const;
  // Songs without an AMQ id (none should) are left out.
  void add(const Play &play);
  // File names learned outside a game, for songs not heard yet or heard before the names were kept.
  void rememberFiles(int annSongId, const QMap<int, QString> &files);
  QMap<int, QString> filesOf(int annSongId) const;
  void clear();

private:
  QHash<int, Record> m_records;
  QHash<int, QMap<int, QString>> m_files;
};
