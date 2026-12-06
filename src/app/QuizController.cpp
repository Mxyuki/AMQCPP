#include "QuizController.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QStandardPaths>
#include <QVariantMap>

#include <algorithm>

#include "SeatPages.h"

namespace {

constexpr auto QuizType = "quiz";
constexpr auto LibraryType = "library";
constexpr auto AllNames = "get all song names";
constexpr auto NameUpdate = "update all song names";
constexpr auto ReturnVoteStart = "return lobby vote start";
constexpr auto NameCacheFile = "song-names.json";
constexpr int CountdownIntervalMs = 100;
constexpr int MaxSuggestions = 40;
// AMQ's quiz shows eight avatars at a time.
constexpr int SeatsPerPage = 8;
// AMQ's own client waits this long into the reveal before its automatic skip vote, so the answer can be seen.
constexpr int RevealAutoSkipDelayMs = 2000;
constexpr qreal MillisecondsPerSecond = 1000.0;
constexpr int FirstGroup = 1;

QString nameCachePath() {
  return QDir(QStandardPaths::writableLocation(QStandardPaths::CacheLocation))
      .filePath(QString::fromLatin1(NameCacheFile));
}

QStringList stringsOf(const QJsonValue &values) {
  QStringList strings;
  for (const QJsonValue &value : values.toArray())
    strings.append(value.toString());
  return strings;
}

}  // namespace

QuizController::QuizController(QObject *parent) : QObject(parent) {
  m_scoreboard.setSourceModel(&m_players);
  m_scoreboard.setSortRole(QuizPlayerModel::ScoreRole);
  m_scoreboard.setDynamicSortFilter(true);
  m_scoreboard.sort(0, Qt::DescendingOrder);
  m_stage.setSourceModel(&m_players);
  m_seats.setSourceModel(&m_stage);
  m_seats.setPlayerIds(QSet<int>());
  m_friendBoard.setSourceModel(&m_players);
  m_friendBoard.setFriendsOnly(true);
  m_friendBoard.setSortRole(QuizPlayerModel::ScoreRole);
  m_friendBoard.sort(0, Qt::DescendingOrder);

  m_countdown.setInterval(CountdownIntervalMs);
  connect(&m_countdown, &QTimer::timeout, this, &QuizController::tick);
  m_autoSkipDelay.setSingleShot(true);
  m_autoSkipDelay.setInterval(RevealAutoSkipDelayMs);
  connect(&m_autoSkipDelay, &QTimer::timeout, this, &QuizController::voteSkip);
  m_resumeCountdown.setSingleShot(true);
  connect(&m_resumeCountdown, &QTimer::timeout, this, &QuizController::changed);
  connect(&m_playback, &QuizPlayback::ready, this, &QuizController::onMediaReady);
  connect(&m_playback, &QuizPlayback::hasVideoChanged, this, &QuizController::changed);
  connect(&m_playback, &QuizPlayback::qualityChanged, this, &QuizController::changed);
  loadNameCache();
}

QString QuizController::phase() const {
  if (!m_quiz)
    return QStringLiteral("none");
  switch (m_quiz->phase) {
    case Quiz::Phase::Loading: return QStringLiteral("loading");
    case Quiz::Phase::Guessing: return QStringLiteral("guessing");
    case Quiz::Phase::Answers: return QStringLiteral("answers");
    case Quiz::Phase::Reveal: return QStringLiteral("reveal");
    case Quiz::Phase::Over: return QStringLiteral("over");
  }
  return {};
}

bool QuizController::canAnswer() const {
  return m_quiz && !m_spectator && m_quiz->phase == Quiz::Phase::Guessing;
}

bool QuizController::showVideo() const {
  if (!m_quiz || m_playback.quality() <= 0 || !m_playback.hasVideo())
    return false;
  return m_quiz->phase == Quiz::Phase::Reveal || !videoHint().isEmpty();
}

bool QuizController::canSkip() const {
  if (!m_quiz || m_spectator)
    return false;
  return (m_quiz->phase == Quiz::Phase::Guessing && m_quiz->skipGuessing) ||
         (m_quiz->phase == Quiz::Phase::Reveal && m_quiz->skipReplay);
}

QVariantMap QuizController::song() const {
  const SongInfo song = m_quiz ? m_quiz->song : SongInfo();
  return {{"annSongId", song.annSongId}, {"animeEnglish", song.animeEnglish}, {"animeRomaji", song.animeRomaji},
          {"name", song.name},           {"artist", song.artist},             {"kind", song.kind},
          {"number", song.number}};
}

bool QuizController::hintsShown() const {
  return m_quiz && m_quiz->rules.hints() && !m_spectator && m_quiz->phase == Quiz::Phase::Guessing;
}

// AMQ greys out a hint once it costs as much as the song is still worth, and the video hints for audio players.
QVariantList QuizController::hints() const {
  if (!m_quiz)
    return {};
  QVariantList list;
  const HintRound &round = m_quiz->hint;
  for (const QuizRules::HintId hint : m_quiz->rules.offeredHints()) {
    const int cost = m_quiz->rules.hintCosts.value(hint, 1);
    const bool used = round.used.contains(hint);
    const bool needsVideo = hint == QuizRules::HintId::TinyVideo || hint == QuizRules::HintId::BlurVideo;
    const bool available = !used && cost < round.songValue && (!needsVideo || m_playback.quality() > 0);
    list.append(QVariantMap{{"id", int(hint)}, {"cost", cost}, {"used", used}, {"available", available}});
  }
  return list;
}

QVariantMap QuizController::infoHint() const {
  if (!m_quiz || !m_quiz->hint.infoKnown)
    return {};
  const SongInfo &info = m_quiz->hint.info;
  return {{"name", info.name}, {"artist", info.artist}, {"kind", info.kind}, {"number", info.number},
          {"year", info.year}, {"season", info.season}, {"animeType", info.animeType}};
}

QString QuizController::videoHint() const {
  if (!m_quiz || m_quiz->phase != Quiz::Phase::Guessing)
    return {};
  if (m_quiz->hint.tinyVideo)
    return QStringLiteral("tiny");
  return m_quiz->hint.blurVideo ? QStringLiteral("blur") : QString();
}

QVariantList QuizController::choices() const {
  QVariantList list;
  if (!m_quiz)
    return list;
  for (const Quiz::Choice &choice : m_quiz->choices)
    list.append(QVariantMap{{"english", choice.english}, {"romaji", choice.romaji}});
  return list;
}

void QuizController::useHint(int hintId) {
  if (hintsShown())
    request(QStringLiteral("use hint"), {{"hintId", hintId}});
}

void QuizController::submitAnswer(const QString &text) {
  const QString answer = text.trimmed();
  if (!canAnswer() || answer.isEmpty())
    return;
  m_myAnswer = answer;
  request(QStringLiteral("quiz answer"), {{"answer", answer}});
  if (m_autoSkipAfterAnswer)
    voteSkip();
  emit changed();
}

QStringList QuizController::suggest(const QString &query) const {
  return m_names.suggest(query, MaxSuggestions);
}

void QuizController::toggleSkip() {
  if (!canSkip())
    return;
  m_skipVoted = !m_skipVoted;
  request(QStringLiteral("skip vote"), {{"skipVote", m_skipVoted}});
  emit changed();
}

void QuizController::joinGame() {
  if (canJoinGame())
    request(QStringLiteral("late join game"));
}

void QuizController::voteReturn(bool accept) {
  if (!returnVotePending())
    return;
  m_returnVoted = true;
  request(QStringLiteral("return lobby vote"), {{"accept", accept}});
  emit changed();
}

void QuizController::askToReturn() {
  if (canAskToReturn())
    request(QStringLiteral("start return lobby vote"));
}

void QuizController::pause() {
  if (canPause())
    request(QStringLiteral("quiz pause"));
}

void QuizController::resume() {
  if (canResume())
    request(QStringLiteral("quiz unpause"));
}

void QuizController::setAutoSkip(bool afterAnswer, bool duringReveal) {
  m_autoSkipAfterAnswer = afterAnswer;
  m_autoSkipDuringReveal = duringReveal;
}

void QuizController::begin(const QJsonObject &starting, bool spectator, bool host, bool skipGuessing,
                           bool skipReplay, const TeamPalette &palette) {
  m_quiz = Quiz::fromJson(starting, m_roomSettings, m_selfName);
  startGame(spectator, host, skipGuessing, skipReplay, palette);
  refresh();
}

// Joining a running game makes a spectator, except in the daily games, which seat the player straight away.
void QuizController::resume(const QJsonObject &joined, bool host, bool skipGuessing, bool skipReplay,
                            const TeamPalette &palette) {
  m_quiz = Quiz::fromRunning(joined, m_selfName);
  startGame(true, host, skipGuessing, skipReplay, palette);
  m_spectator = selfPlayer() == nullptr;
  if (!m_spectator)
    requestNames();
  m_queuedNext = m_quiz->upcoming;
  if (m_quiz->phase == Quiz::Phase::Guessing)
    startCountdown(m_quiz->elapsedSeconds);
  if (m_quiz->media.songId >= 0) {
    m_resumePlayback = m_quiz->phase != Quiz::Phase::Loading;
    m_playback.load(m_quiz->media,
                    m_resumePlayback ? QuizPlayback::Delivery::Stream : QuizPlayback::Delivery::Preload);
  } else if (m_queuedNext) {
    m_playback.load(*m_queuedNext);
    m_queuedNext.reset();
  }
  refresh();
}

void QuizController::startGame(bool spectator, bool host, bool skipGuessing, bool skipReplay,
                               const TeamPalette &palette) {
  if (m_quiz->gameMode.isEmpty())
    m_quiz->gameMode = m_gameMode;
  m_quiz->skipGuessing = skipGuessing;
  m_quiz->skipReplay = skipReplay;
  m_spectator = spectator;
  m_host = host;
  m_palette = palette;
  m_myAnswer.clear();
  m_skipVoted = false;
  m_returnVoted = false;
  m_pickedGroup = 0;
  m_pickedSeatPage = -1;
  startRecord();
  if (!spectator)
    requestNames();
}

int QuizController::viewedGroup() const {
  if (m_pickedGroup > 0)
    return m_pickedGroup;
  const int own = selfGroup();
  return own > 0 ? own : FirstGroup;
}

QString QuizController::themedTeamCode() const {
  return m_quiz && m_quiz->themedTeam ? m_quiz->themedTeam->code : QString();
}

void QuizController::viewGroup(int group) {
  if (!m_quiz || group < FirstGroup || group > groupCount())
    return;
  m_pickedGroup = group == selfGroup() ? 0 : group;
  refresh();
}

void QuizController::showSeatPage(int page) {
  if (page < 0 || page >= seatPageCount())
    return;
  m_pickedSeatPage = page;
  refresh();
}

int QuizController::seatPage() const {
  if (m_pickedSeatPage >= 0 && m_pickedSeatPage < seatPageCount())
    return m_pickedSeatPage;
  const Quiz::Player *self = selfPlayer();
  for (qsizetype page = 0; self && page < m_seatPages.size(); ++page) {
    if (m_seatPages[page].contains(self->id))
      return static_cast<int>(page);
  }
  return 0;
}

// The seats shown are those of the group on stage, in its order, split into pages.
void QuizController::splitSeats() {
  QList<SeatPages::Seat> seats;
  for (int row = 0; row < m_stage.rowCount(); ++row) {
    const QModelIndex index = m_stage.index(row, 0);
    seats.append({index.data(QuizPlayerModel::PlayerIdRole).toInt(), index.data(QuizPlayerModel::TeamRole).toInt(),
                  index.data(QuizPlayerModel::ScoreRole).toInt()});
  }
  m_seatPages = SeatPages::split(seats, SeatsPerPage);
  const int page = seatPage();
  const QList<int> ids = page < seatPageCount() ? m_seatPages[page] : QList<int>();
  m_seats.setPlayerIds(QSet<int>(ids.begin(), ids.end()));
}

void QuizController::setUpThemedTeam() {
  if (themed() && !m_quiz->themedTeam)
    request(QStringLiteral("setup themed team"));
}

void QuizController::toggleThemedTeamPublic() {
  if (themedTeamHost())
    request(QStringLiteral("change themed team public state"));
}

void QuizController::handleCommand(const QString &name, const QJsonValue &data) {
  if (name == QLatin1String(AllNames) || name == QLatin1String(NameUpdate)) {
    receiveNames(name, data.toObject());
    return;
  }
  if (!m_quiz)
    return;
  const Quiz::Phase before = m_quiz->phase;
  const Quiz::Result result = m_quiz->apply(name, data);
  switch (result.outcome) {
    case Quiz::Outcome::Ignored: return;
    case Quiz::Outcome::MediaReady: m_playback.load(m_quiz->media); break;
    case Quiz::Outcome::SongStarted:
      m_myAnswer.clear();
      m_skipVoted = false;
      m_autoSkipDelay.stop();
      startCountdown(0);
      m_playback.playLoaded();
      break;
    case Quiz::Outcome::JoinedGame:
      m_spectator = false;
      requestNames();
      break;
    case Quiz::Outcome::Resuming:
      m_resumeCountdown.start(static_cast<int>(m_quiz->resumeSeconds * MillisecondsPerSecond));
      break;
    case Quiz::Outcome::Finished: {
      const QJsonObject lobbyInfo = result.lobbyInfo;
      reset();
      emit finished(lobbyInfo);
      return;
    }
    case Quiz::Outcome::Updated: break;
  }
  if (name == QLatin1String(ReturnVoteStart)) {
    // The host who asked has already voted yes.
    m_returnVoted = data.toObject().value("invokingHost").toString() == m_selfName;
  }
  if (before != m_quiz->phase && m_quiz->phase == Quiz::Phase::Reveal) {
    m_skipVoted = false;
    onReveal();
  }
  if (m_quiz->phase != Quiz::Phase::Guessing)
    m_countdown.stop();
  refresh();
}

void QuizController::reset() {
  if (m_record && !m_record->songs.isEmpty())
    emit gameRecorded(*m_record);
  m_record.reset();
  m_countdown.stop();
  m_autoSkipDelay.stop();
  m_resumeCountdown.stop();
  m_playback.stop();
  m_quiz.reset();
  m_myAnswer.clear();
  m_secondsLeft = 0;
  m_skipVoted = false;
  m_returnVoted = false;
  m_resumePlayback = false;
  m_queuedNext.reset();
  m_pickedGroup = 0;
  m_players.setPlayers({}, m_selfName, m_palette);
  m_stage.setGroup(0);
  emit changed();
  emit countdownChanged();
}

void QuizController::request(const QString &command, const QJsonObject &data) {
  emit commandRequested(QString::fromLatin1(QuizType), command, data);
}

void QuizController::refresh() {
  m_players.setPlayers(m_quiz ? m_quiz->players : QList<Quiz::Player>(), m_selfName, m_palette);
  if (m_pickedGroup > groupCount())
    m_pickedGroup = 0;
  m_stage.setGroup(groupCount() > 1 ? viewedGroup() : 0);
  splitSeats();
  emit changed();
}

void QuizController::tick() {
  if (!m_quiz)
    return;
  const qreal elapsed = m_elapsedOffset + static_cast<qreal>(m_roundClock.elapsed()) / MillisecondsPerSecond;
  m_secondsLeft = std::max<qreal>(0, m_quiz->guessSeconds - elapsed);
  emit countdownChanged();
  if (m_secondsLeft <= 0)
    m_countdown.stop();
}

void QuizController::startCountdown(qreal elapsedSeconds) {
  m_elapsedOffset = elapsedSeconds;
  m_secondsLeft = std::max<qreal>(0, m_quiz->guessSeconds - elapsedSeconds);
  m_roundClock.start();
  m_countdown.start();
}

// Spectators never tell the server a video is ready; players do. A game joined midway plays its current song as soon
// as it is loaded, then loads the next one behind it.
void QuizController::onMediaReady(int songId) {
  if (m_resumePlayback) {
    m_resumePlayback = false;
    m_playback.playLoaded();
    if (m_quiz && m_quiz->phase == Quiz::Phase::Reveal)
      m_playback.replay();
    if (m_queuedNext) {
      m_playback.load(*m_queuedNext);
      m_queuedNext.reset();
    }
    return;
  }
  if (!m_spectator)
    request(QStringLiteral("video ready"), {{"songId", songId}});
}

void QuizController::onReveal() {
  m_playback.replay();
  recordSong();
  if (m_autoSkipDuringReveal && !m_spectator)
    m_autoSkipDelay.start();
}

void QuizController::startRecord() {
  m_record = GameHistory::Game{QDateTime::currentDateTime(), m_roomName, {}};
}

void QuizController::recordSong() {
  if (!m_quiz)
    return;
  const Quiz::Player *self = selfPlayer();
  GameHistory::Song entry{m_quiz->song, {}, false};
  if (self) {
    entry.answer = self->answer.isEmpty() ? m_myAnswer : self->answer;
    entry.correct = self->correct;
  }
  const int others = otherPlayerCount();
  if (m_record) {
    m_record->songs.append(entry);
    m_record->playerCount = std::max(m_record->playerCount, others + 1);
  }
  const SongRecords::Play play{m_quiz->song, entry.answer, entry.correct, others,
                               self ? self->listStatus : 0, QDateTime::currentDateTime()};
  emit songRevealed(play, self && !m_spectator);
}

const Quiz::Player *QuizController::selfPlayer() const {
  if (!m_quiz)
    return nullptr;
  for (const Quiz::Player &player : m_quiz->players) {
    if (player.name == m_selfName)
      return &player;
  }
  return nullptr;
}

bool QuizController::isSelfPlayer(int gamePlayerId) const {
  const Quiz::Player *self = selfPlayer();
  return self && self->id == gamePlayerId;
}

int QuizController::otherPlayerCount() const {
  const auto isOther = [this](const Quiz::Player &player) { return player.inGame && player.name != m_selfName; };
  const auto playing = std::count_if(m_quiz->players.begin(), m_quiz->players.end(), isOther);
  return static_cast<int>(playing);
}

void QuizController::voteSkip() {
  if (canSkip() && !m_skipVoted)
    toggleSkip();
}

void QuizController::requestNames() {
  const QString library = QString::fromLatin1(LibraryType);
  if (m_names.isEmpty())
    emit commandRequested(library, QString::fromLatin1(AllNames), {});
  else
    emit commandRequested(library, QString::fromLatin1(NameUpdate), {{"currentVersion", m_names.version()}});
}

void QuizController::receiveNames(const QString &message, const QJsonObject &data) {
  const int version = data.value("version").toInt();
  if (message == QLatin1String(AllNames))
    m_names.setNames(stringsOf(data.value("names")), version);
  else
    m_names.applyUpdate(stringsOf(data.value("deleted")), stringsOf(data.value("new")), version);
  saveNameCache();
}

void QuizController::loadNameCache() {
  QFile file(nameCachePath());
  if (file.open(QIODevice::ReadOnly))
    m_names = AnswerSuggestions::fromJson(file.readAll());
}

void QuizController::saveNameCache() const {
  QDir().mkpath(QFileInfo(nameCachePath()).absolutePath());
  QFile file(nameCachePath());
  if (file.open(QIODevice::WriteOnly))
    file.write(m_names.toJson());
}
