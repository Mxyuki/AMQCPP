#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

#include <QFutureWatcher>
#include <QHash>
#include <QJsonObject>
#include <QJsonValue>
#include <QList>
#include <QTimer>
#include <QVariantMap>

#include "LibrarySongModel.h"
#include "SongLibrary.h"
#include "SongPreview.h"
#include "SongRecords.h"

class AmqSession;

// The song library: every song AMQ can play (its master list, kept in the cache), the player's record on each song
// heard in a game, the filters of the library page, one song opened in detail, and the export of what it lists.
// File links come with the reveal; for other songs they are asked one at a time, never in a burst.
class LibraryController : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(bool loading READ loading NOTIFY stateChanged)
  Q_PROPERTY(QString error READ error NOTIFY stateChanged)
  Q_PROPERTY(int songCount READ songCount NOTIFY stateChanged)
  Q_PROPERTY(int playedCount READ playedCount NOTIFY recordsChanged)
  Q_PROPERTY(int resultCount READ resultCount NOTIFY resultsChanged)
  Q_PROPERTY(LibrarySongModel *results READ results CONSTANT)
  Q_PROPERTY(SongPreview *preview READ preview CONSTANT)
  Q_PROPERTY(QVariantMap filter READ filter NOTIFY filterChanged)
  Q_PROPERTY(QVariantList statusNames READ statusNames CONSTANT)
  Q_PROPERTY(int activeFilterCount READ activeFilterCount NOTIFY filterChanged)
  Q_PROPERTY(QVariantMap selected READ selected NOTIFY selectedChanged)
  Q_PROPERTY(QVariantMap revealed READ revealed NOTIFY revealedChanged)
  Q_PROPERTY(bool exporting READ exporting NOTIFY exportChanged)
  Q_PROPERTY(int exportDone READ exportDone NOTIFY exportChanged)
  Q_PROPERTY(int exportTotal READ exportTotal NOTIFY exportChanged)

public:
  // Past this many songs without links, an export leaves the rest without links rather than ask AMQ for each.
  static constexpr int MaxLinkLookups = 300;

  explicit LibraryController(AmqSession *session, QObject *parent = nullptr);

  bool loading() const { return m_loading; }
  QString error() const { return m_error; }
  int songCount() const { return static_cast<int>(m_library.size()); }
  int playedCount() const { return static_cast<int>(m_records.records().size()); }
  int resultCount() const { return m_results.rowCount(); }
  LibrarySongModel *results() { return &m_results; }
  SongPreview *preview() { return &m_preview; }
  QVariantMap filter() const;
  int activeFilterCount() const;
  QVariantMap selected() const { return m_selected; }
  QVariantMap revealed() const { return m_revealed; }
  bool exporting() const { return m_exporting; }
  int exportDone() const;
  int exportTotal() const { return m_exportTotal; }

  // The page opened: reads the cached list, then asks AMQ whether a newer one exists and for the anime list.
  Q_INVOKABLE void open();
  Q_INVOKABLE void setFilter(const QString &key, const QVariant &value);
  Q_INVOKABLE void clearFilters();
  Q_INVOKABLE void select(int annSongId);
  // Builds the export of the listed songs; exportReady carries it once the missing links have been asked for.
  Q_INVOKABLE void exportResults();
  Q_INVOKABLE void cancelExport();

  QVariantList statusNames() const;
  // Which of the five watch statuses (watching, completed, on hold, dropped, planning) count as "on my list" until the filter picks its own.
  void setIncludedStatuses(const QList<bool> &included);
  // Offline (signed out, or a replay), links are never asked for: nobody would answer.
  void setOnline(bool online);
  // A song was revealed in a game; it counts only when the player was playing, not watching.
  void recordReveal(const SongRecords::Play &play, bool counted);
  // What the library and the records know of a song.
  SongInfo songOf(int annSongId) const;
  // The songs the page lists, in its order.
  QList<SongInfo> resultSongs() const;
  void handleCommand(const QString &name, const QJsonValue &data);
  void reset();

signals:
  void commandRequested(const QString &type, const QString &command, const QJsonObject &data);
  void stateChanged();
  void filterChanged();
  void resultsChanged();
  void recordsChanged();
  void selectedChanged();
  void revealedChanged();
  void exportChanged();
  void exportReady(const QString &json);

private:
  void request(const QString &command, const QJsonObject &data = {});
  void loadCachedList();
  void downloadList(const QString &masterId);
  void parseList(const QByteArray &json, bool fromServer);
  void installList();
  void receiveStatuses(const QJsonObject &data);
  void receiveExtendedInfo(const QJsonObject &data);
  void applyFilter();
  bool onList(int annId) const;
  const QList<bool> &listStatuses() const;
  QVariantMap describe(int annSongId) const;
  QVariantMap recordToVariant(const SongRecords::Record *record) const;
  // Asks AMQ for the song next: its links, and its guess rate among all players.
  void lookUp(int annSongId);
  void lookupNext();
  void finishLookup();
  void finishExport();
  void setError(const QString &error);
  void loadRecords();
  void storeRecords() const;

  AmqSession *m_session;
  SongLibrary m_library;
  SongRecords m_records;
  LibrarySongModel m_results;
  SongPreview m_preview;
  SongFilter m_filter;
  QFutureWatcher<SongLibrary> m_parser;
  QHash<int, int> m_animeStatuses;
  QList<bool> m_includedStatuses;
  QList<int> m_lookups;
  QTimer m_filterDelay;
  QTimer m_lookupGap;
  QTimer m_lookupTimeout;
  QTimer m_saveDelay;
  QVariantMap m_selected;
  QVariantMap m_revealed;
  QString m_error;
  QString m_downloadingId;
  int m_selectedId = -1;
  int m_lookupInFlight = -1;
  int m_selectedGlobalPercent = -1;
  int m_exportTotal = 0;
  bool m_loading = false;
  bool m_cacheRead = false;
  bool m_parsingFromServer = false;
  bool m_exporting = false;
  bool m_online = false;
};
