#include "SongLibrary.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QStringList>

#include <algorithm>
#include <array>

#include "AnswerSuggestions.h"

namespace {

constexpr std::array<const char *, 3> KindKeys{"OP", "ED", "INS"};

struct Performer {
  QString name;
  QString search;
  // How many people sing: 1 for an artist, the distinct artists of a group and its subgroups, 0 when unknown.
  int members = 0;
};

QString joinedSearch(const QStringList &names) {
  QStringList folded;
  for (const QString &name : names)
    folded.append(AnswerSuggestions::normalize(name));
  folded.removeDuplicates();
  return folded.join(QLatin1Char('|'));
}

QStringList namesOf(const QJsonObject &map, const QJsonArray &ids) {
  QStringList names;
  for (const QJsonValue &id : ids)
    names.append(map.value(QString::number(id.toInt())).toObject().value("name").toString());
  return names;
}

// The artists of a group, its subgroups included; a group met twice is counted once.
void collectMembers(const QJsonObject &groupMap, const QJsonObject &group, QSet<int> &artists,
                    QSet<int> &seenGroups) {
  for (const QJsonValue &artist : group.value("artistMembers").toArray())
    artists.insert(artist.toInt());
  for (const QJsonValue &subgroupId : group.value("groupMembers").toArray()) {
    if (seenGroups.contains(subgroupId.toInt()))
      continue;
    seenGroups.insert(subgroupId.toInt());
    collectMembers(groupMap, groupMap.value(QString::number(subgroupId.toInt())).toObject(), artists, seenGroups);
  }
}

int memberCount(const QJsonObject &groupMap, const QJsonObject &group) {
  QSet<int> artists;
  QSet<int> seenGroups{group.value("groupId").toInt()};
  collectMembers(groupMap, group, artists, seenGroups);
  return static_cast<int>(artists.size());
}

// Artists and groups by id: their name, and everything a search for them should find (other names, members).
struct Performers {
  QHash<int, Performer> artists;
  QHash<int, Performer> groups;

  static Performers fromMasterList(const QJsonObject &artistMap, const QJsonObject &groupMap) {
    Performers performers;
    for (const QJsonValue &value : artistMap) {
      const QJsonObject artist = value.toObject();
      QStringList names{artist.value("name").toString()};
      names.append(namesOf(artistMap, artist.value("altNameLinks").toArray()));
      performers.artists.insert(artist.value("songArtistId").toInt(), {names.first(), joinedSearch(names), 1});
    }
    for (const QJsonValue &value : groupMap) {
      const QJsonObject group = value.toObject();
      QStringList names{group.value("name").toString()};
      names.append(namesOf(groupMap, group.value("altNameLinks").toArray()));
      names.append(namesOf(artistMap, group.value("artistMembers").toArray()));
      names.append(namesOf(groupMap, group.value("groupMembers").toArray()));
      performers.groups.insert(group.value("groupId").toInt(),
                               {names.first(), joinedSearch(names), memberCount(groupMap, group)});
    }
    return performers;
  }

  // role is "song", "composer" or "arranger": the song names "<role>ArtistId" or "<role>GroupId".
  Performer of(const QJsonObject &song, QLatin1StringView role = QLatin1StringView("song")) const {
    if (const QJsonValue artist = song.value(role + QLatin1String("ArtistId")); !artist.isNull())
      return artists.value(artist.toInt());
    if (const QJsonValue group = song.value(role + QLatin1String("GroupId")); !group.isNull())
      return groups.value(group.toInt());
    return {};
  }
};

bool kindWanted(const SongFilter &filter, int kind) {
  switch (kind) {
    case SongInfo::Opening: return filter.openings;
    case SongInfo::Ending: return filter.endings;
    case SongInfo::Insert: return filter.inserts;
    default: return true;
  }
}

bool containsAll(const QString &haystack, const QStringList &words) {
  return std::all_of(words.begin(), words.end(),
                     [&haystack](const QString &word) { return haystack.contains(word); });
}

bool textMatches(const SongFilter &filter, const SongLibrary::Entry &entry, const QStringList &words) {
  if (words.isEmpty())
    return true;
  switch (filter.field) {
    case SongFilter::Field::Anime: return containsAll(entry.animeSearch, words);
    case SongFilter::Field::Song: return containsAll(entry.songSearch, words);
    case SongFilter::Field::Artist: return containsAll(entry.artistSearch, words);
    case SongFilter::Field::Composer: return containsAll(entry.composerSearch, words);
    case SongFilter::Field::Arranger: return containsAll(entry.arrangerSearch, words);
    case SongFilter::Field::All: break;
  }
  return std::all_of(words.begin(), words.end(), [&entry](const QString &word) {
    return entry.animeSearch.contains(word) || entry.songSearch.contains(word) || entry.artistSearch.contains(word);
  });
}

bool membersMatch(const SongFilter &filter, int members) {
  return filter.maxMembers <= 0 || (members > 0 && members <= filter.maxMembers);
}

bool recordMatches(const SongFilter &filter, const SongRecords::Record *record) {
  if (filter.played == SongFilter::Played::Played && !record)
    return false;
  if (filter.played == SongFilter::Played::NeverPlayed && record)
    return false;
  if (filter.company == SongFilter::Company::Solo && (!record || record->solo.plays == 0))
    return false;
  if (filter.company == SongFilter::Company::AtMost && (!record || record->fewestOthers > filter.maxOthers))
    return false;
  if (filter.minRate <= 0 && filter.maxRate >= SongFilter::MaxRate)
    return true;
  const int rate = record ? record->recentRate() : -1;
  return rate >= filter.minRate && rate <= filter.maxRate;
}

bool listMatches(const SongFilter &filter, bool onList) {
  switch (filter.list) {
    case SongFilter::ListState::OnList: return onList;
    case SongFilter::ListState::NotOnList: return !onList;
    case SongFilter::ListState::Any: break;
  }
  return true;
}

bool animeOrder(const SongLibrary::Entry &left, const SongLibrary::Entry &right) {
  const int byName = QString::compare(left.song.anime(), right.song.anime(), Qt::CaseInsensitive);
  if (byName != 0)
    return byName < 0;
  if (left.song.kind != right.song.kind)
    return left.song.kind < right.song.kind;
  return left.song.number < right.song.number;
}

}  // namespace

SongLibrary SongLibrary::fromMasterList(const QByteArray &json) {
  const QJsonObject master = QJsonDocument::fromJson(json).object();
  const Performers performers =
      Performers::fromMasterList(master.value("artistMap").toObject(), master.value("groupMap").toObject());
  const QJsonObject songMap = master.value("songMap").toObject();

  SongLibrary library;
  library.m_masterId = master.value("masterListId").toVariant().toString();
  for (const QJsonValue &value : master.value("animeMap").toObject()) {
    const QJsonObject anime = value.toObject();
    const QJsonObject mainNames = anime.value("mainNames").toObject();
    QStringList animeNames;
    for (const QJsonValue &name : anime.value("names").toArray())
      animeNames.append(name.toObject().value("name").toString());
    const QString animeSearch = joinedSearch(animeNames);

    SongInfo base;
    base.annId = anime.value("annId").toInt(-1);
    base.animeEnglish = mainNames.value("EN").toString();
    base.animeRomaji = mainNames.value("JA").toString();
    base.animeType = anime.value("category").toObject().value("name").toString();
    base.year = anime.value("year").toInt();
    base.season = anime.value("seasonId").toInt(-1);

    const QJsonObject links = anime.value("songLinks").toObject();
    for (const char *key : KindKeys) {
      for (const QJsonValue &linkValue : links.value(QLatin1String(key)).toArray()) {
        const QJsonObject link = linkValue.toObject();
        const QJsonObject song = songMap.value(QString::number(link.value("songId").toInt())).toObject();
        const Performer performer = performers.of(song);
        const Performer composer = performers.of(song, QLatin1StringView("composer"));
        const Performer arranger = performers.of(song, QLatin1StringView("arranger"));
        Entry entry{base,          animeSearch,     AnswerSuggestions::normalize(song.value("name").toString()),
                    performer.search, composer.search, arranger.search};
        entry.song.annSongId = link.value("annSongId").toInt(-1);
        entry.song.name = song.value("name").toString();
        entry.song.artist = performer.name;
        entry.song.composer = composer.name;
        entry.song.arranger = arranger.name;
        entry.members = performer.members;
        entry.song.kind = link.value("type").toInt();
        entry.song.number = link.value("number").toInt();
        library.add(entry);
      }
    }
  }
  return library;
}

SongLibrary::Entry SongLibrary::entryFor(const SongInfo &song) {
  return {song,
          joinedSearch({song.animeEnglish, song.animeRomaji}),
          AnswerSuggestions::normalize(song.name),
          AnswerSuggestions::normalize(song.artist),
          AnswerSuggestions::normalize(song.composer),
          AnswerSuggestions::normalize(song.arranger)};
}

const SongLibrary::Entry *SongLibrary::find(int annSongId) const {
  const auto it = m_index.constFind(annSongId);
  return it == m_index.constEnd() ? nullptr : &m_entries.at(it.value());
}

void SongLibrary::addMissing(const SongRecords &records) {
  for (const SongRecords::Record &record : records.records()) {
    if (!find(record.song.annSongId))
      add(entryFor(record.song));
  }
}

void SongLibrary::add(const Entry &entry) {
  if (entry.song.annSongId < 0 || m_index.contains(entry.song.annSongId))
    return;
  m_index.insert(entry.song.annSongId, m_entries.size());
  m_entries.append(entry);
}

QList<qsizetype> SongFilter::apply(const SongLibrary &library, const SongRecords &records,
                                   const std::function<bool(int annId)> &onList) const {
  const QStringList words = AnswerSuggestions::normalize(text).split(QLatin1Char(' '), Qt::SkipEmptyParts);
  const QList<SongLibrary::Entry> &entries = library.entries();
  QList<qsizetype> matches;
  for (qsizetype index = 0; index < entries.size(); ++index) {
    const SongLibrary::Entry &entry = entries.at(index);
    if (!kindWanted(*this, entry.song.kind) || !membersMatch(*this, entry.members) ||
        !textMatches(*this, entry, words))
      continue;
    if (!recordMatches(*this, records.find(entry.song.annSongId)))
      continue;
    if (list != ListState::Any && !listMatches(*this, onList(entry.song.annId)))
      continue;
    matches.append(index);
  }

  const auto recordOf = [&](qsizetype index) { return records.find(entries.at(index).song.annSongId); };
  const auto byAnime = [&](qsizetype left, qsizetype right) {
    return animeOrder(entries.at(left), entries.at(right));
  };
  std::sort(matches.begin(), matches.end(), byAnime);
  switch (sort) {
    case Sort::Anime: break;
    case Sort::MostPlayed:
      std::stable_sort(matches.begin(), matches.end(), [&](qsizetype left, qsizetype right) {
        const SongRecords::Record *a = recordOf(left);
        const SongRecords::Record *b = recordOf(right);
        return (a ? a->totalPlays() : 0) > (b ? b->totalPlays() : 0);
      });
      break;
    case Sort::LowestRate:
      // Songs never answered alone go last.
      std::stable_sort(matches.begin(), matches.end(), [&](qsizetype left, qsizetype right) {
        const SongRecords::Record *a = recordOf(left);
        const SongRecords::Record *b = recordOf(right);
        const int rateA = a && a->recentRate() >= 0 ? a->recentRate() : MaxRate + 1;
        const int rateB = b && b->recentRate() >= 0 ? b->recentRate() : MaxRate + 1;
        return rateA < rateB;
      });
      break;
    case Sort::LastPlayed:
      std::stable_sort(matches.begin(), matches.end(), [&](qsizetype left, qsizetype right) {
        const SongRecords::Record *a = recordOf(left);
        const SongRecords::Record *b = recordOf(right);
        return (a ? a->lastPlayed : QDateTime()) > (b ? b->lastPlayed : QDateTime());
      });
      break;
  }
  return matches;
}
