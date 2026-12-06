#pragma once

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QString>

#include <functional>

#include "SongInfo.h"
#include "SongRecords.h"

// Every song AMQ can play, from its master list ("/libraryMasterList"), ready to search by anime, song, artist,
// composer or arranger.
// Songs the player heard that the list doesn't hold yet are added from the records.
class SongLibrary {
public:
  struct Entry {
    SongInfo song;
    // Folded for search: every name of the anime, the song name, the performer with their other names and members.
    QString animeSearch;
    QString songSearch;
    QString artistSearch;
    QString composerSearch;
    QString arrangerSearch;
    // Singers of the performer: 1 alone, more for a group, 0 when the list doesn't say.
    int members = 0;
  };

  static SongLibrary fromMasterList(const QByteArray &json);
  static Entry entryFor(const SongInfo &song);

  QString masterId() const { return m_masterId; }
  const QList<Entry> &entries() const { return m_entries; }
  qsizetype size() const { return m_entries.size(); }
  const Entry *find(int annSongId) const;
  // Adds the recorded songs the master list doesn't know.
  void addMissing(const SongRecords &records);

private:
  void add(const Entry &entry);

  QString m_masterId;
  QList<Entry> m_entries;
  QHash<int, qsizetype> m_index;
};

// What the library page shows: a search in one field or all, and filters on the player's own games and anime list.
struct SongFilter {
  // All looks in the anime, the song and the performer; composers and arrangers are searched on their own.
  enum class Field { All, Anime, Song, Artist, Composer, Arranger };
  enum class Played { Any, Played, NeverPlayed };
  enum class Company { Any, Solo, AtMost };
  enum class ListState { Any, OnList, NotOnList };
  enum class Sort { Anime, MostPlayed, LowestRate, LastPlayed };

  static constexpr int MaxRate = 100;

  QString text;
  Field field = Field::All;
  bool openings = true;
  bool endings = true;
  bool inserts = true;
  Played played = Played::Any;
  Company company = Company::Any;
  int maxOthers = 1;
  // Songs sung by at most this many people; 0 lets every song in.
  int maxMembers = 0;
  ListState list = ListState::Any;
  // The watch statuses that count as "on my list", from watching to plan to watch; empty follows the account's own.
  QList<bool> statuses;
  // Right answers among the last ones given alone, in percent; songs without any are left out once it is narrowed.
  int minRate = 0;
  int maxRate = MaxRate;
  Sort sort = Sort::Anime;

  // The entries that match, as indexes into the library, in the chosen order.
  QList<qsizetype> apply(const SongLibrary &library, const SongRecords &records,
                         const std::function<bool(int annId)> &onList) const;
};
