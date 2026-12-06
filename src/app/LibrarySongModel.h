#pragma once

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

#include <QList>

#include "SongLibrary.h"
#include "SongRecords.h"

// The songs the library page lists: the library's entries picked by the filter, with the player's record on each.
class LibrarySongModel : public QAbstractListModel {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")

public:
  enum Role {
    AnnSongIdRole = Qt::UserRole + 1,
    AnimeRole,
    NameRole,
    ArtistRole,
    KindCodeRole,
    SoloPlaysRole,
    SoloCorrectRole,
    SharedPlaysRole,
    SharedCorrectRole,
    // The last answers given alone, newest first: true where right.
    RecentRole,
  };

  LibrarySongModel(const SongLibrary &library, const SongRecords &records, QObject *parent = nullptr);

  int rowCount(const QModelIndex &parent = {}) const override;
  QVariant data(const QModelIndex &index, int role) const override;
  QHash<int, QByteArray> roleNames() const override;

  static QVariantList recentResults(const SongRecords::Record &record);

  void setRows(const QList<qsizetype> &rows);
  const QList<qsizetype> &rows() const { return m_rows; }
  // The records changed under the rows: their numbers are redrawn.
  void refreshRecords();

private:
  const SongLibrary &m_library;
  const SongRecords &m_records;
  QList<qsizetype> m_rows;
};
