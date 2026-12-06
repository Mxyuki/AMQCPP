#include "TrainingController.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

#include <algorithm>

#include "CustomQuiz.h"
#include "HistoryController.h"
#include "LibraryController.h"
#include "SongImport.h"

namespace {

constexpr auto DecksFile = "training.json";
constexpr auto QuizCreatorType = "quizCreator";
constexpr auto SaveQuizCommand = "save quiz";
constexpr auto SaveQuizReply = "save custom quiz";
constexpr auto DeleteQuizCommand = "delete quiz";
constexpr auto PlayerQuizzesCommand = "load player quizzes";
constexpr auto QuizListReply = "load custom quizzes";
// Every deck plays in this one quiz. A quiz of this name already on the account (left by an earlier install) is
// taken back rather than filling another slot.
constexpr auto TrainingQuizName = "AMQ Client Training";
// The quiz browser numbers its requests up from 1; the server ignores ids below 1, so training takes one the
// browser never reaches.
constexpr int TrainingLoadId = 1000000;
// Typing answers, counting right answers: AMQ's own defaults for a custom quiz room.
constexpr int TypingAnswers = 1;
constexpr int CountScoring = 1;

QString decksPath() {
  const QDir folder(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
  return folder.filePath(QString::fromLatin1(DecksFile));
}

QString dueText(const TrainingDeck::Card &card, const QDate &today) {
  if (card.state == TrainingDeck::State::New)
    return {};
  const qint64 days = today.daysTo(card.due.date());
  if (days <= 0)
    return TrainingController::tr("Today");
  return TrainingController::tr("In %n day(s)", "", static_cast<int>(days));
}

QVariantMap deckToVariant(const TrainingDeck &deck, const QDateTime &now) {
  const TrainingDeck::Due due = deck.due(now);
  const TrainingDeck::Stats stats = deck.stats();
  return {{"id", deck.id},
          {"name", deck.name},
          {"total", stats.total},
          {"dueNew", due.newCards},
          {"dueLearning", due.learning},
          {"dueReview", due.review},
          {"dueTotal", due.total()},
          {"newCards", stats.newCards},
          {"learning", stats.learning},
          {"young", stats.young},
          {"mature", stats.mature},
          {"learned", stats.learned},
          {"retention", stats.retention},
          {"runSize", deck.runSize},
          {"newPerDay", deck.newPerDay}};
}

}  // namespace

TrainingController::TrainingController(LibraryController *library, HistoryController *history, QObject *parent)
    : QObject(parent), m_library(library), m_history(history) {
  QFile file(decksPath());
  if (file.open(QIODevice::ReadOnly))
    m_decks = TrainingDecks::fromJson(file.readAll());
}

QVariantList TrainingController::decks() const {
  const QDateTime now = QDateTime::currentDateTime();
  QVariantList list;
  for (const TrainingDeck &deck : m_decks.decks())
    list.append(deckToVariant(deck, now));
  return list;
}

QString TrainingController::createDeck(const QString &name) {
  const QString trimmed = name.trimmed().left(MaxNameLength);
  if (trimmed.isEmpty())
    return {};
  const QString id = m_decks.create(trimmed, QDateTime::currentDateTime()).id;
  store();
  emit decksChanged();
  return id;
}

void TrainingController::renameDeck(const QString &deckId, const QString &name) {
  TrainingDeck *deck = m_decks.find(deckId);
  const QString trimmed = name.trimmed().left(MaxNameLength);
  if (!deck || trimmed.isEmpty() || trimmed == deck->name)
    return;
  deck->name = trimmed;
  store();
  emit decksChanged();
}

void TrainingController::deleteDeck(const QString &deckId) {
  const TrainingDeck *deck = m_decks.find(deckId);
  if (!deck || (deckId == m_activeId && busy()))
    return;
  if (deckId == m_activeId)
    setPhase(Phase::Idle);
  m_decks.remove(deckId);
  if (m_decks.decks().isEmpty() && m_decks.quizId > 0) {
    deleteQuiz(m_decks.quizId);
    m_decks.quizId = 0;
  }
  store();
  emit decksChanged();
}

void TrainingController::setRunSize(const QString &deckId, int runSize) {
  TrainingDeck *deck = m_decks.find(deckId);
  if (!deck)
    return;
  deck->runSize = std::clamp(runSize, 1, TrainingDeck::MaxRunSize);
  store();
  emit decksChanged();
}

void TrainingController::setNewPerDay(const QString &deckId, int newPerDay) {
  TrainingDeck *deck = m_decks.find(deckId);
  if (!deck)
    return;
  deck->newPerDay = std::max(0, newPerDay);
  store();
  emit decksChanged();
}

int TrainingController::addLibraryResults(const QString &deckId) {
  return addSongs(deckId, m_library->resultSongs());
}

int TrainingController::addSong(const QString &deckId, int annSongId) {
  return addSongs(deckId, {m_library->songOf(annSongId)});
}

int TrainingController::addGame(const QString &deckId, int gameIndex) {
  return addSongs(deckId, m_history->songsOf(gameIndex));
}

int TrainingController::importFile(const QString &deckId, const QUrl &file) {
  QFile input(file.isLocalFile() ? file.toLocalFile() : file.toString());
  if (!input.open(QIODevice::ReadOnly))
    return -1;
  const QList<SongInfo> songs = SongImport::parse(input.readAll());
  return songs.isEmpty() ? -1 : addSongs(deckId, songs);
}

void TrainingController::removeSong(const QString &deckId, int annSongId) {
  TrainingDeck *deck = m_decks.find(deckId);
  if (!deck)
    return;
  deck->remove(annSongId);
  store();
  emit decksChanged();
}

QVariantList TrainingController::cards(const QString &deckId) const {
  const TrainingDeck *deck = m_decks.find(deckId);
  if (!deck)
    return {};
  const QDate today = QDate::currentDate();
  QVariantList list;
  for (const TrainingDeck::Card &card : deck->cards) {
    const SongInfo song = known(card.song);
    list.append(QVariantMap{{"annSongId", song.annSongId},
                            {"anime", song.anime().isEmpty() ? tr("Song %1").arg(song.annSongId) : song.anime()},
                            {"name", song.name},
                            {"artist", song.artist},
                            {"kindCode", song.kindCode()},
                            {"state", TrainingDeck::stateName(card.state)},
                            {"due", dueText(card, today)},
                            {"reviews", card.reviews},
                            {"correct", card.correct}});
  }
  return list;
}

void TrainingController::train(const QString &deckId) {
  TrainingDeck *deck = m_decks.find(deckId);
  if (!deck || busy())
    return;
  m_activeId = deckId;
  const QList<int> run = deck->nextRun(QDateTime::currentDateTime());
  if (run.isEmpty()) {
    setPhase(Phase::Idle, tr("Nothing due today."));
    return;
  }
  m_retriedAsNew = false;
  m_roomLeft = false;
  m_pendingRun = run;
  if (m_decks.quizId > 0) {
    setPhase(Phase::SavingToHost, tr("Preparing the quiz…"));
    saveQuiz();
    return;
  }
  setPhase(Phase::FindingQuiz, tr("Preparing the quiz…"));
  emit commandRequested(QString::fromLatin1(QuizCreatorType), QString::fromLatin1(PlayerQuizzesCommand),
                        {{"loadId", TrainingLoadId}});
}

void TrainingController::recordReveal(const SongRecords::Play &play, bool counted) {
  if (m_phase != Phase::Playing || !counted || !m_run.contains(play.song.annSongId))
    return;
  TrainingDeck *deck = m_decks.find(m_activeId);
  if (!deck)
    return;
  deck->review(play.song.annSongId, play.correct, QDateTime::currentDateTime());
  m_run.remove(play.song.annSongId);
  store();
  emit decksChanged();
}

// The game is over, whole or not: the next run goes into the quiz, so starting again plays what is due now.
void TrainingController::finishGame() {
  if (m_phase != Phase::Playing)
    return;
  TrainingDeck *deck = m_decks.find(m_activeId);
  if (!deck)
    return;
  const QList<int> run = deck->nextRun(QDateTime::currentDateTime());
  if (run.isEmpty()) {
    setPhase(Phase::Playing, tr("All done for today."));
    return;
  }
  m_pendingRun = run;
  setPhase(Phase::SavingAfterRun, tr("Updating the quiz…"));
  saveQuiz();
}

void TrainingController::leaveRoom() {
  if (m_phase == Phase::Playing)
    setPhase(Phase::Idle);
  else if (m_phase == Phase::SavingAfterRun)
    m_roomLeft = true;
}

void TrainingController::handleCommand(const QString &name, const QJsonValue &data) {
  if (name == QLatin1String(SaveQuizReply))
    receiveSave(data.toObject());
  else if (name == QLatin1String(QuizListReply) && data.toObject().value("loadId").toInt() == TrainingLoadId)
    receivePlayerQuizzes(data.toObject().value("quizzes").toArray());
}

void TrainingController::reset() {
  setPhase(Phase::Idle);
}

int TrainingController::addSongs(const QString &deckId, const QList<SongInfo> &songs) {
  TrainingDeck *deck = m_decks.find(deckId);
  if (!deck)
    return 0;
  QList<SongInfo> completed;
  for (const SongInfo &song : songs)
    completed.append(known(song));
  const int added = deck->add(completed);
  if (added > 0) {
    store();
    emit decksChanged();
  }
  return added;
}

// A song as the library knows it, keeping the files the source gave when the library has none.
SongInfo TrainingController::known(const SongInfo &song) const {
  SongInfo merged = m_library->songOf(song.annSongId);
  if (merged.annSongId < 0 || (merged.name.isEmpty() && merged.anime().isEmpty()))
    return song;
  if (merged.files.isEmpty())
    merged.files = song.files;
  return merged;
}

void TrainingController::receivePlayerQuizzes(const QJsonArray &quizzes) {
  if (m_phase != Phase::FindingQuiz)
    return;
  for (const QJsonValue &quiz : quizzes) {
    const CustomQuiz found = CustomQuiz::fromJson(quiz.toObject());
    if (found.name == QLatin1String(TrainingQuizName)) {
      m_decks.quizId = found.id;
      break;
    }
  }
  setPhase(Phase::SavingToHost, m_status);
  saveQuiz();
}

void TrainingController::saveQuiz() {
  const QJsonValue quizId = m_decks.quizId > 0 ? QJsonValue(m_decks.quizId) : QJsonValue(QJsonValue::Null);
  const QJsonObject quiz = TrainingDeck::quizSave(QString::fromLatin1(TrainingQuizName), m_pendingRun);
  emit commandRequested(QString::fromLatin1(QuizCreatorType), QString::fromLatin1(SaveQuizCommand),
                        {{"quizSave", quiz}, {"quizId", quizId}});
}

void TrainingController::deleteQuiz(int quizId) {
  emit commandRequested(QString::fromLatin1(QuizCreatorType), QString::fromLatin1(DeleteQuizCommand),
                        {{"quizId", quizId}});
}

void TrainingController::deleteStaleQuizzes() {
  for (const int quizId : std::as_const(m_decks.staleQuizIds))
    deleteQuiz(quizId);
  m_decks.staleQuizIds.clear();
}

void TrainingController::receiveSave(const QJsonObject &payload) {
  if (m_phase != Phase::SavingToHost && m_phase != Phase::SavingAfterRun)
    return;
  const TrainingDeck *deck = m_decks.find(m_activeId);
  if (!deck) {
    setPhase(Phase::Idle);
    return;
  }
  if (!payload.value("success").toBool()) {
    // The quiz may have been deleted on AMQ meanwhile: a new one takes its place, once.
    if (m_decks.quizId > 0 && !m_retriedAsNew) {
      m_retriedAsNew = true;
      m_decks.quizId = 0;
      saveQuiz();
      return;
    }
    // AMQ gives no reason; a new quiz failing almost always means every slot is taken.
    const QString reason = m_decks.quizId > 0 ? tr("Couldn't save the quiz.") : tr("Free a custom quiz slot.");
    setPhase(m_phase == Phase::SavingAfterRun ? Phase::Playing : Phase::Idle, reason);
    return;
  }
  m_decks.quizId = payload.value("quizId").toInt(m_decks.quizId);
  deleteStaleQuizzes();
  store();
  m_run = QSet<int>(m_pendingRun.begin(), m_pendingRun.end());
  const bool hosting = m_phase == Phase::SavingToHost;
  if (m_roomLeft) {
    setPhase(Phase::Idle);
    return;
  }
  setPhase(Phase::Playing, tr("%n song(s) to train.", "", static_cast<int>(m_pendingRun.size())));
  if (hosting) {
    emit hostRequested({{"quizId", m_decks.quizId}, {"solo", true}, {"answerType", TypingAnswers},
                        {"scoreType", CountScoring}},
                       deck->name);
  } else {
    emit quizRefreshRequested(m_decks.quizId);
  }
}

void TrainingController::setPhase(Phase phase, const QString &status) {
  m_phase = phase;
  m_status = status;
  if (phase == Phase::Idle)
    m_run.clear();
  emit statusChanged();
}

void TrainingController::store() const {
  QDir().mkpath(QFileInfo(decksPath()).absolutePath());
  QFile file(decksPath());
  if (file.open(QIODevice::WriteOnly))
    file.write(m_decks.toJson());
}
