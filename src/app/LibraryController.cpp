#include "LibraryController.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QPointer>
#include <QStandardPaths>
#include <QUrlQuery>
#include <QtConcurrent/QtConcurrentRun>

#include "AmqSession.h"
#include "UserSettingsController.h"

#include <utility>

namespace {

constexpr auto LibraryType = "library";
constexpr auto MasterIdCommand = "get current master list id";
constexpr auto StatusListCommand = "get anime status list";
constexpr auto ExtendedInfoCommand = "get song extended info";
constexpr auto MasterListPath = "libraryMasterList";
constexpr auto MasterListCacheFile = "master-list.json";
constexpr auto RecordsFile = "songs.json";
constexpr int FilterDelayMs = 150;
// One link request at a time, a short pause between them: AMQ's own library asks for one song per click.
constexpr int LookupGapMs = 120;
constexpr int LookupTimeoutMs = 6000;
constexpr int SaveDelayMs = 1500;
constexpr int StatusCount = 5;

QList<bool> statusesFrom(const QVariantList &values) {
  QList<bool> statuses;
  for (const QVariant &value : values)
    statuses.append(value.toBool());
  return statuses.size() == StatusCount ? statuses : QList<bool>();
}

QString masterListCachePath() {
  return QDir(QStandardPaths::writableLocation(QStandardPaths::CacheLocation))
      .filePath(QString::fromLatin1(MasterListCacheFile));
}

QString recordsPath() {
  return QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
      .filePath(QString::fromLatin1(RecordsFile));
}

bool writeFile(const QString &path, const QByteArray &bytes) {
  QDir().mkpath(QFileInfo(path).absolutePath());
  QFile file(path);
  return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
}

QString vintageText(const SongInfo &song) {
  if (song.year <= 0)
    return {};
  switch (song.season) {
    case 0: return LibraryController::tr("Winter %1").arg(song.year);
    case 1: return LibraryController::tr("Spring %1").arg(song.year);
    case 2: return LibraryController::tr("Summer %1").arg(song.year);
    case 3: return LibraryController::tr("Fall %1").arg(song.year);
    default: return QString::number(song.year);
  }
}

// "TV · Spring 2011 · 26% guess rate": what AMQ knows of the anime and how often everyone gets the song.
QString factsOf(const SongInfo &song, int globalPercent) {
  QStringList facts{song.animeType, vintageText(song)};
  if (globalPercent >= 0)
    facts.append(LibraryController::tr("%1% guess rate").arg(globalPercent));
  facts.removeAll(QString());
  return facts.join(QStringLiteral(" · "));
}

QVariantList fileLinks(const QMap<int, QString> &files) {
  QVariantList links;
  for (auto it = files.begin(); it != files.end(); ++it) {
    const QString label = it.key() == SongInfo::Audio ? QStringLiteral("MP3") : QStringLiteral("%1p").arg(it.key());
    links.append(QVariantMap{{"label", label}, {"resolution", it.key()}, {"url", SongInfo::fileUrl(it.value())}});
  }
  return links;
}

QVariantList animeLinks(const SongInfo &song) {
  const QJsonObject sites = song.toExportJson().value("animeLinks").toObject();
  const QList<std::pair<const char *, QString>> names{{"myAnimeList", QStringLiteral("MyAnimeList")},
                                                      {"aniList", QStringLiteral("AniList")},
                                                      {"kitsu", QStringLiteral("Kitsu")},
                                                      {"animeNewsNetwork", QStringLiteral("ANN")}};
  QVariantList links;
  for (const auto &[key, label] : names) {
    if (sites.contains(QLatin1String(key)))
      links.append(QVariantMap{{"label", label}, {"url", sites.value(QLatin1String(key)).toString()}});
  }
  return links;
}

QVariantList answersToVariant(const QList<SongRecords::Answer> &answers) {
  QVariantList list;
  for (const SongRecords::Answer &answer : answers)
    list.append(QVariantMap{{"answer", answer.text}, {"correct", answer.correct}, {"played", answer.played}});
  return list;
}

}  // namespace

LibraryController::LibraryController(AmqSession *session, QObject *parent)
    : QObject(parent), m_session(session), m_results(m_library, m_records), m_includedStatuses(StatusCount, true) {
  m_filterDelay.setSingleShot(true);
  m_filterDelay.setInterval(FilterDelayMs);
  connect(&m_filterDelay, &QTimer::timeout, this, &LibraryController::applyFilter);
  m_lookupGap.setSingleShot(true);
  m_lookupGap.setInterval(LookupGapMs);
  connect(&m_lookupGap, &QTimer::timeout, this, &LibraryController::lookupNext);
  m_lookupTimeout.setSingleShot(true);
  m_lookupTimeout.setInterval(LookupTimeoutMs);
  connect(&m_lookupTimeout, &QTimer::timeout, this, &LibraryController::finishLookup);
  m_saveDelay.setSingleShot(true);
  m_saveDelay.setInterval(SaveDelayMs);
  connect(&m_saveDelay, &QTimer::timeout, this, &LibraryController::storeRecords);
  connect(&m_parser, &QFutureWatcher<SongLibrary>::finished, this, &LibraryController::installList);
  m_revealed = recordToVariant(nullptr);
  loadRecords();
}

QVariantMap LibraryController::filter() const {
  return {{"text", m_filter.text},
          {"field", static_cast<int>(m_filter.field)},
          {"openings", m_filter.openings},
          {"endings", m_filter.endings},
          {"inserts", m_filter.inserts},
          {"played", static_cast<int>(m_filter.played)},
          {"company", static_cast<int>(m_filter.company)},
          {"maxOthers", m_filter.maxOthers},
          {"maxMembers", m_filter.maxMembers},
          {"list", static_cast<int>(m_filter.list)},
          {"statuses", QVariantList(listStatuses().begin(), listStatuses().end())},
          {"minRate", m_filter.minRate},
          {"maxRate", m_filter.maxRate},
          {"sort", static_cast<int>(m_filter.sort)}};
}

int LibraryController::activeFilterCount() const {
  const bool kinds = !m_filter.openings || !m_filter.endings || !m_filter.inserts;
  const bool rate = m_filter.minRate > 0 || m_filter.maxRate < SongFilter::MaxRate;
  return (kinds ? 1 : 0) + (m_filter.played != SongFilter::Played::Any ? 1 : 0) +
         (m_filter.company != SongFilter::Company::Any ? 1 : 0) +
         (m_filter.list != SongFilter::ListState::Any ? 1 : 0) + (rate ? 1 : 0) +
         (m_filter.maxMembers > 0 ? 1 : 0);
}

int LibraryController::exportDone() const {
  const int pending = static_cast<int>(m_lookups.size()) + (m_lookupInFlight >= 0 ? 1 : 0);
  return std::max(0, m_exportTotal - pending);
}

void LibraryController::open() {
  if (!m_cacheRead) {
    m_cacheRead = true;
    loadCachedList();
  }
  request(QString::fromLatin1(MasterIdCommand));
  request(QString::fromLatin1(StatusListCommand));
}

void LibraryController::setFilter(const QString &key, const QVariant &value) {
  if (filter().value(key) == value)
    return;
  if (key == QLatin1String("text"))
    m_filter.text = value.toString();
  else if (key == QLatin1String("field"))
    m_filter.field = static_cast<SongFilter::Field>(value.toInt());
  else if (key == QLatin1String("openings"))
    m_filter.openings = value.toBool();
  else if (key == QLatin1String("endings"))
    m_filter.endings = value.toBool();
  else if (key == QLatin1String("inserts"))
    m_filter.inserts = value.toBool();
  else if (key == QLatin1String("played"))
    m_filter.played = static_cast<SongFilter::Played>(value.toInt());
  else if (key == QLatin1String("company"))
    m_filter.company = static_cast<SongFilter::Company>(value.toInt());
  else if (key == QLatin1String("maxOthers"))
    m_filter.maxOthers = value.toInt();
  else if (key == QLatin1String("maxMembers"))
    m_filter.maxMembers = value.toInt();
  else if (key == QLatin1String("list"))
    m_filter.list = static_cast<SongFilter::ListState>(value.toInt());
  else if (key == QLatin1String("statuses"))
    m_filter.statuses = statusesFrom(value.toList());
  else if (key == QLatin1String("minRate"))
    m_filter.minRate = value.toInt();
  else if (key == QLatin1String("maxRate"))
    m_filter.maxRate = value.toInt();
  else if (key == QLatin1String("sort"))
    m_filter.sort = static_cast<SongFilter::Sort>(value.toInt());
  else
    return;
  emit filterChanged();
  m_filterDelay.start();
}

void LibraryController::clearFilters() {
  SongFilter cleared;
  cleared.text = m_filter.text;
  cleared.field = m_filter.field;
  cleared.sort = m_filter.sort;
  m_filter = cleared;
  emit filterChanged();
  m_filterDelay.start();
}

void LibraryController::select(int annSongId) {
  m_selectedId = annSongId;
  m_selectedGlobalPercent = -1;
  if (annSongId >= 0)
    lookUp(annSongId);
  m_selected = annSongId >= 0 ? describe(annSongId) : QVariantMap();
  emit selectedChanged();
}

void LibraryController::exportResults() {
  if (m_exporting)
    return;
  m_lookups.clear();
  for (qsizetype row : m_results.rows()) {
    const int annSongId = m_library.entries().at(row).song.annSongId;
    if (m_online && m_records.filesOf(annSongId).isEmpty() && m_lookups.size() < MaxLinkLookups)
      m_lookups.append(annSongId);
  }
  m_exporting = true;
  m_exportTotal = static_cast<int>(m_lookups.size());
  emit exportChanged();
  if (m_lookupInFlight < 0)
    lookupNext();
}

void LibraryController::cancelExport() {
  if (!m_exporting)
    return;
  m_exporting = false;
  m_lookups.clear();
  m_exportTotal = 0;
  emit exportChanged();
}

void LibraryController::setIncludedStatuses(const QList<bool> &included) {
  if (included.size() != StatusCount || included == m_includedStatuses)
    return;
  m_includedStatuses = included;
  if (!m_filter.statuses.isEmpty())
    return;
  emit filterChanged();
  if (m_filter.list != SongFilter::ListState::Any)
    m_filterDelay.start();
}

void LibraryController::setOnline(bool online) {
  m_online = online;
  if (!online)
    reset();
}

void LibraryController::recordReveal(const SongRecords::Play &play, bool counted) {
  const int annSongId = play.song.annSongId;
  if (counted)
    m_records.add(play);
  else
    m_records.rememberFiles(annSongId, play.song.files);
  m_saveDelay.start();
  m_revealed = recordToVariant(m_records.find(annSongId));
  m_revealed.insert("annSongId", annSongId);
  emit revealedChanged();
  emit recordsChanged();
  if (counted && !m_library.find(annSongId)) {
    m_results.setRows({});
    m_library.addMissing(m_records);
    applyFilter();
    emit stateChanged();
  } else {
    m_results.refreshRecords();
  }
  if (annSongId == m_selectedId)
    select(annSongId);
}

void LibraryController::handleCommand(const QString &name, const QJsonValue &data) {
  const QJsonObject fields = data.toObject();
  if (name == QLatin1String(MasterIdCommand)) {
    const QString masterId = fields.value("masterListId").toVariant().toString();
    const bool fresh = masterId != m_library.masterId() && masterId != m_downloadingId;
    if (!masterId.isEmpty() && fresh && !m_parser.isRunning())
      downloadList(masterId);
  } else if (name == QLatin1String(StatusListCommand)) {
    receiveStatuses(fields);
  } else if (name == QLatin1String(ExtendedInfoCommand)) {
    receiveExtendedInfo(fields);
  }
}

void LibraryController::reset() {
  m_lookups.clear();
  m_lookupInFlight = -1;
  m_lookupTimeout.stop();
  m_lookupGap.stop();
  m_preview.stop();
  cancelExport();
}

void LibraryController::request(const QString &command, const QJsonObject &data) {
  emit commandRequested(QString::fromLatin1(LibraryType), command, data);
}

void LibraryController::loadCachedList() {
  QFile file(masterListCachePath());
  if (!file.open(QIODevice::ReadOnly)) {
    m_library.addMissing(m_records);
    applyFilter();
    return;
  }
  parseList(file.readAll(), false);
}

void LibraryController::downloadList(const QString &masterId) {
  m_downloadingId = masterId;
  m_loading = true;
  emit stateChanged();
  const QPointer<LibraryController> alive(this);
  m_session->get(
      QString::fromLatin1(MasterListPath), QUrlQuery{{"masterId", masterId}},
      [this, alive](const QByteArray &body) {
        if (alive)
          parseList(body, true);
      },
      [this, alive](const QString &) {
        if (!alive)
          return;
        m_downloadingId.clear();
        m_loading = false;
        setError(tr("Song list unavailable."));
      });
}

// The list is large (tens of thousands of songs): it is read on another thread so the page never freezes.
void LibraryController::parseList(const QByteArray &json, bool fromServer) {
  m_loading = true;
  m_parsingFromServer = fromServer;
  emit stateChanged();
  if (fromServer && !writeFile(masterListCachePath(), json))
    setError(tr("Couldn't save the song list."));
  m_parser.setFuture(QtConcurrent::run([json] { return SongLibrary::fromMasterList(json); }));
}

void LibraryController::installList() {
  SongLibrary parsed = m_parser.result();
  m_loading = false;
  m_downloadingId.clear();
  if (parsed.size() == 0) {
    if (m_parsingFromServer)
      setError(tr("Song list unavailable."));
    m_library.addMissing(m_records);
  } else {
    m_results.setRows({});
    m_library = std::move(parsed);
    m_library.addMissing(m_records);
    m_error.clear();
  }
  emit stateChanged();
  applyFilter();
}

void LibraryController::receiveStatuses(const QJsonObject &data) {
  m_animeStatuses.clear();
  const QJsonObject statuses = data.value("animeListMap").toObject();
  for (auto it = statuses.begin(); it != statuses.end(); ++it)
    m_animeStatuses.insert(it.key().toInt(), it.value().toInt());
  if (m_filter.list != SongFilter::ListState::Any)
    m_filterDelay.start();
}

void LibraryController::receiveExtendedInfo(const QJsonObject &data) {
  const int annSongId = data.value("annSongId").toInt(-1);
  m_records.rememberFiles(annSongId, SongInfo::filesFromJson(data.value("fileNameMap").toObject()));
  m_saveDelay.start();
  if (annSongId == m_selectedId) {
    m_selectedGlobalPercent = data.contains("globalPercent") ? data.value("globalPercent").toInt() : -1;
    m_selected = describe(annSongId);
    emit selectedChanged();
  }
  if (annSongId == m_lookupInFlight)
    finishLookup();
}

void LibraryController::applyFilter() {
  m_filterDelay.stop();
  m_results.setRows(m_filter.apply(m_library, m_records, [this](int annId) { return onList(annId); }));
  emit resultsChanged();
}

bool LibraryController::onList(int annId) const {
  const int status = m_animeStatuses.value(annId);
  return status >= 1 && status <= StatusCount && listStatuses().at(status - 1);
}

const QList<bool> &LibraryController::listStatuses() const {
  return m_filter.statuses.size() == StatusCount ? m_filter.statuses : m_includedStatuses;
}

QVariantList LibraryController::statusNames() const {
  QVariantList names;
  for (int status = 0; status < StatusCount; ++status)
    names.append(UserSettingsController::statusName(status));
  return names;
}

SongInfo LibraryController::songOf(int annSongId) const {
  SongInfo song;
  const SongLibrary::Entry *entry = m_library.find(annSongId);
  if (const SongRecords::Record *record = m_records.find(annSongId))
    song = record->song;
  else if (entry)
    song = entry->song;
  // Songs recorded before credits were kept get them from the list.
  if (entry && song.composer.isEmpty() && song.arranger.isEmpty()) {
    song.composer = entry->song.composer;
    song.arranger = entry->song.arranger;
  }
  if (song.files.isEmpty())
    song.files = m_records.filesOf(annSongId);
  return song;
}

QList<SongInfo> LibraryController::resultSongs() const {
  QList<SongInfo> songs;
  for (const qsizetype row : m_results.rows())
    songs.append(songOf(m_library.entries().at(row).song.annSongId));
  return songs;
}

QVariantMap LibraryController::describe(int annSongId) const {
  const SongInfo song = songOf(annSongId);
  const bool lookingUp = m_lookupInFlight == annSongId || m_lookups.contains(annSongId);
  QVariantMap details = recordToVariant(m_records.find(annSongId));
  details.insert(QVariantMap{{"annSongId", annSongId},
                  {"anime", song.anime()},
                  {"romaji", song.animeRomaji != song.anime() ? song.animeRomaji : QString()},
                  {"name", song.name},
                  {"artist", song.artist},
                  {"composer", song.composer},
                  {"arranger", song.arranger},
                  {"kindCode", song.kindCode()},
                  {"facts", factsOf(song, m_selectedGlobalPercent)},
                  {"links", fileLinks(song.files)},
                  {"animeLinks", animeLinks(song)},
                  {"lookingUp", song.files.isEmpty() && lookingUp}});
  return details;
}

QVariantMap LibraryController::recordToVariant(const SongRecords::Record *record) const {
  if (!record)
    return {{"known", false}, {"soloPlays", 0}, {"soloCorrect", 0}, {"sharedPlays", 0}, {"sharedCorrect", 0},
            {"answers", QVariantList()}, {"recent", QVariantList()}};
  return {{"known", true},
          {"soloPlays", record->solo.plays},
          {"soloCorrect", record->solo.correct},
          {"sharedPlays", record->shared.plays},
          {"sharedCorrect", record->shared.correct},
          {"answers", answersToVariant(record->answers)},
          {"recent", LibrarySongModel::recentResults(*record)}};
}

void LibraryController::lookUp(int annSongId) {
  if (!m_online || annSongId == m_lookupInFlight || m_lookups.contains(annSongId))
    return;
  m_lookups.prepend(annSongId);
  if (m_lookupInFlight < 0 && !m_lookupGap.isActive())
    lookupNext();
}

void LibraryController::lookupNext() {
  if (m_lookupInFlight >= 0)
    return;
  if (m_lookups.isEmpty()) {
    if (m_exporting)
      finishExport();
    return;
  }
  m_lookupInFlight = m_lookups.takeFirst();
  if (m_exporting)
    emit exportChanged();
  request(QString::fromLatin1(ExtendedInfoCommand), {{"annSongId", m_lookupInFlight}, {"includeFileNames", true}});
  m_lookupTimeout.start();
}

void LibraryController::finishLookup() {
  m_lookupTimeout.stop();
  const int finished = m_lookupInFlight;
  m_lookupInFlight = -1;
  if (finished == m_selectedId) {
    m_selected = describe(finished);
    emit selectedChanged();
  }
  m_lookupGap.start();
}

void LibraryController::finishExport() {
  QList<QJsonObject> songs;
  for (qsizetype row : m_results.rows()) {
    const int annSongId = m_library.entries().at(row).song.annSongId;
    songs.append(SongRecords::exportSong(songOf(annSongId), m_records.find(annSongId)));
  }
  m_exporting = false;
  m_exportTotal = 0;
  emit exportChanged();
  emit exportReady(QString::fromUtf8(SongRecords::exportList(songs)));
}

void LibraryController::setError(const QString &error) {
  m_error = error;
  emit stateChanged();
}

void LibraryController::loadRecords() {
  QFile file(recordsPath());
  if (file.open(QIODevice::ReadOnly))
    m_records = SongRecords::fromJson(file.readAll());
}

void LibraryController::storeRecords() const {
  writeFile(recordsPath(), m_records.toJson());
}
