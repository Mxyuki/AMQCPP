#include "LibrarySongModel.h"

LibrarySongModel::LibrarySongModel(const SongLibrary &library, const SongRecords &records, QObject *parent)
    : QAbstractListModel(parent), m_library(library), m_records(records) {}

int LibrarySongModel::rowCount(const QModelIndex &parent) const {
  return parent.isValid() ? 0 : static_cast<int>(m_rows.size());
}

QVariant LibrarySongModel::data(const QModelIndex &index, int role) const {
  if (!index.isValid() || index.row() >= m_rows.size())
    return {};
  const SongInfo &song = m_library.entries().at(m_rows.at(index.row())).song;
  const SongRecords::Record *record = m_records.find(song.annSongId);
  switch (role) {
    case AnnSongIdRole: return song.annSongId;
    case AnimeRole: return song.anime();
    case NameRole: return song.name;
    case ArtistRole: return song.artist;
    case KindCodeRole: return song.kindCode();
    case SoloPlaysRole: return record ? record->solo.plays : 0;
    case SoloCorrectRole: return record ? record->solo.correct : 0;
    case SharedPlaysRole: return record ? record->shared.plays : 0;
    case SharedCorrectRole: return record ? record->shared.correct : 0;
    case RecentRole: return record ? recentResults(*record) : QVariantList();
    default: return {};
  }
}

QHash<int, QByteArray> LibrarySongModel::roleNames() const {
  return {{AnnSongIdRole, "annSongId"},         {AnimeRole, "anime"},
          {NameRole, "name"},                   {ArtistRole, "artist"},
          {KindCodeRole, "kindCode"},           {SoloPlaysRole, "soloPlays"},
          {SoloCorrectRole, "soloCorrect"},     {SharedPlaysRole, "sharedPlays"},
          {SharedCorrectRole, "sharedCorrect"}, {RecentRole, "recent"}};
}

void LibrarySongModel::setRows(const QList<qsizetype> &rows) {
  beginResetModel();
  m_rows = rows;
  endResetModel();
}

void LibrarySongModel::refreshRecords() {
  if (!m_rows.isEmpty())
    emit dataChanged(index(0), index(static_cast<int>(m_rows.size()) - 1));
}

QVariantList LibrarySongModel::recentResults(const SongRecords::Record &record) {
  QVariantList recent;
  for (const SongRecords::Answer &answer : record.answers)
    recent.append(answer.correct);
  return recent;
}
