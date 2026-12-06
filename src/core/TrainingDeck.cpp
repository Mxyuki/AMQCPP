#include "TrainingDeck.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QRandomGenerator>
#include <QUuid>

#include <algorithm>
#include <cmath>

namespace {

constexpr int DefaultGuessSeconds = 20;
const QJsonArray FullSampleRange{0, 100};

TrainingDeck::State stateOf(const QString &name) {
  if (name == QLatin1String("learning"))
    return TrainingDeck::State::Learning;
  if (name == QLatin1String("review"))
    return TrainingDeck::State::Review;
  return TrainingDeck::State::New;
}

QString dateText(const QDateTime &time) {
  return time.isValid() ? time.toUTC().toString(Qt::ISODate) : QString();
}

QDateTime dateOf(const QJsonValue &value) {
  return QDateTime::fromString(value.toString(), Qt::ISODate).toLocalTime();
}

QJsonObject cardToJson(const TrainingDeck::Card &card) {
  return {{"song", card.song.toJson()},    {"state", TrainingDeck::stateName(card.state)},
          {"interval", card.intervalDays}, {"ease", card.ease},
          {"reviews", card.reviews},       {"correct", card.correct},
          {"lapses", card.lapses},         {"due", dateText(card.due)},
          {"last", dateText(card.lastReview)}};
}

TrainingDeck::Card cardFromJson(const QJsonObject &json) {
  TrainingDeck::Card card;
  card.song = SongInfo::fromJson(json.value("song").toObject());
  card.state = stateOf(json.value("state").toString());
  card.intervalDays = json.value("interval").toInt();
  card.ease = json.value("ease").toDouble(TrainingDeck::StartEase);
  card.reviews = json.value("reviews").toInt();
  card.correct = json.value("correct").toInt();
  card.lapses = json.value("lapses").toInt();
  card.due = dateOf(json.value("due"));
  card.lastReview = dateOf(json.value("last"));
  return card;
}

auto isDeck(const QString &id) {
  return [&id](const TrainingDeck &deck) { return deck.id == id; };
}

QDateTime endOfDay(const QDateTime &now) {
  return QDateTime(now.date().addDays(1), QTime(0, 0));
}

// Songs of one anime share the anime's id; a song imported by id alone falls back on its name.
QString animeKey(const SongInfo &song) {
  return song.annId >= 0 ? QString::number(song.annId) : song.anime();
}

// Shuffles, then moves a song away from an identical neighbour when a later song of another anime can take its
// place, so one anime's songs don't play back to back.
QList<const TrainingDeck::Card *> spreadOut(QList<const TrainingDeck::Card *> run) {
  std::shuffle(run.begin(), run.end(), *QRandomGenerator::global());
  for (qsizetype i = 1; i < run.size(); ++i) {
    if (animeKey(run[i]->song) != animeKey(run[i - 1]->song))
      continue;
    for (qsizetype j = i + 1; j < run.size(); ++j) {
      if (animeKey(run[j]->song) != animeKey(run[i - 1]->song)) {
        std::swap(run[i], run[j]);
        break;
      }
    }
  }
  return run;
}

// A song for which only the id was imported is named after it until the library fills it in.
bool lacksNames(const SongInfo &song) {
  return song.name.isEmpty() && song.anime().isEmpty();
}

}  // namespace

QString TrainingDeck::stateName(State state) {
  switch (state) {
    case State::Learning: return QStringLiteral("learning");
    case State::Review: return QStringLiteral("review");
    case State::New: break;
  }
  return QStringLiteral("new");
}

TrainingDeck TrainingDeck::fromJson(const QJsonObject &json) {
  TrainingDeck deck;
  deck.id = json.value("id").toString();
  deck.name = json.value("name").toString();
  deck.created = dateOf(json.value("created"));
  deck.m_day = QDate::fromString(json.value("newDay").toString(), Qt::ISODate);
  deck.m_newSeen = json.value("newSeen").toInt();
  deck.m_reviewedToday = json.value("reviewedToday").toInt();
  for (const QJsonValue &card : json.value("cards").toArray())
    deck.cards.append(cardFromJson(card.toObject()));
  // Decks of older versions kept their new songs in the order they were imported (often one anime after another).
  if (!json.value("shuffled").toBool())
    deck.shuffleNewCards();
  return deck;
}

QJsonObject TrainingDeck::toJson() const {
  QJsonArray list;
  for (const Card &card : cards)
    list.append(cardToJson(card));
  return {{"id", id},
          {"name", name},
          {"created", dateText(created)},
          {"newDay", m_day.toString(Qt::ISODate)},
          {"newSeen", m_newSeen},
          {"reviewedToday", m_reviewedToday},
          {"shuffled", true},
          {"cards", list}};
}

QJsonObject TrainingDeck::quizSave(const QString &name, const QList<int> &annSongIds) {
  QJsonArray blocks;
  for (const int annSongId : annSongIds)
    blocks.append(QJsonObject{{"connectUp", false}, {"locked", false}, {"annSongId", annSongId}});
  const QJsonObject rules{{"randomOrder", false},
                          {"songCount", static_cast<int>(annSongIds.size())},
                          {"guessTime", QJsonObject{{"guessTime", DefaultGuessSeconds}, {"extraGuessTime", 0}}},
                          {"samplePoint", QJsonObject{{"samplePoint", FullSampleRange}}},
                          {"playBackSpeed", QJsonObject{{"playBackSpeed", 1}}},
                          {"duplicates", true},
                          {"guessModes", QJsonObject{{"song", true}, {"tinyVideo", false}, {"blurVideo", false}}},
                          {"blocks", blocks}};
  return {{"name", name},
          {"description", QString()},
          {"tags", QJsonArray()},
          {"ruleBlocks", QJsonArray{rules}},
          {"ruleBlockRandomOrder", false}};
}

// New songs join in random order: an import is often sorted by anime, which would teach one anime at a time.
int TrainingDeck::add(const QList<SongInfo> &songs) {
  QList<SongInfo> shuffled = songs;
  std::shuffle(shuffled.begin(), shuffled.end(), *QRandomGenerator::global());
  int added = 0;
  for (const SongInfo &song : shuffled) {
    if (song.annSongId < 0 || find(song.annSongId))
      continue;
    cards.append(Card{song});
    ++added;
  }
  return added;
}

void TrainingDeck::remove(int annSongId) {
  cards.removeIf([annSongId](const Card &card) { return card.song.annSongId == annSongId; });
}

const TrainingDeck::Card *TrainingDeck::find(int annSongId) const {
  const auto it = std::find_if(cards.begin(), cards.end(),
                               [annSongId](const Card &card) { return card.song.annSongId == annSongId; });
  return it == cards.end() ? nullptr : &*it;
}

void TrainingDeck::complete(const SongInfo &song) {
  for (Card &card : cards) {
    if (card.song.annSongId != song.annSongId)
      continue;
    const QMap<int, QString> files = card.song.files;
    if (lacksNames(card.song))
      card.song = song;
    if (card.song.files.isEmpty())
      card.song.files = files.isEmpty() ? song.files : files;
    return;
  }
}

void TrainingDeck::review(int annSongId, bool correct, const QDateTime &now) {
  const auto it = std::find_if(cards.begin(), cards.end(),
                               [annSongId](const Card &card) { return card.song.annSongId == annSongId; });
  if (it == cards.end())
    return;
  Card &card = *it;
  countReview(now.date(), card.state == State::New);
  ++card.reviews;
  card.lastReview = now;
  if (!correct) {
    if (card.state == State::Review) {
      ++card.lapses;
      card.ease = std::max(MinEase, card.ease - LapseEasePenalty);
    }
    card.state = State::Learning;
    card.intervalDays = 0;
    card.due = now;
    return;
  }
  ++card.correct;
  const bool graduating = card.state != State::Review;
  card.state = State::Review;
  const int grown = static_cast<int>(std::lround(card.intervalDays * card.ease));
  card.intervalDays = graduating ? 1 : std::min(MaxIntervalDays, std::max(card.intervalDays + 1, grown));
  card.due = now.addDays(card.intervalDays);
}

QList<int> TrainingDeck::nextRun(const QDateTime &now) const {
  QList<const Card *> learning;
  QList<const Card *> review;
  QList<const Card *> fresh;
  const QDateTime dayEnd = endOfDay(now);
  for (const Card &card : cards) {
    if (card.state == State::Learning)
      learning.append(&card);
    else if (card.state == State::Review && card.due < dayEnd)
      review.append(&card);
    else if (card.state == State::New)
      fresh.append(&card);
  }
  std::stable_sort(learning.begin(), learning.end(),
                   [](const Card *left, const Card *right) { return left->lastReview < right->lastReview; });
  std::stable_sort(review.begin(), review.end(),
                   [](const Card *left, const Card *right) { return left->due < right->due; });
  fresh = fresh.mid(0, newLeftToday(now));

  // Missed songs first, then the most overdue, then new ones, until the quiz is full; then mixed.
  QList<const Card *> picked;
  for (const QList<const Card *> *group : {&learning, &review, &fresh}) {
    for (const Card *card : *group) {
      if (picked.size() < MaxRunSize)
        picked.append(card);
    }
  }
  QList<int> run;
  for (const Card *card : spreadOut(picked))
    run.append(card->song.annSongId);
  return run;
}

TrainingDeck::Due TrainingDeck::due(const QDateTime &now) const {
  Due due;
  int fresh = 0;
  const QDateTime dayEnd = endOfDay(now);
  for (const Card &card : cards) {
    if (card.state == State::Learning)
      ++due.learning;
    else if (card.state == State::Review && card.due < dayEnd)
      ++due.review;
    else if (card.state == State::New)
      ++fresh;
  }
  due.newCards = std::min(fresh, newLeftToday(now));
  return due;
}

TrainingDeck::Goal TrainingDeck::goal(const QDateTime &now) const {
  const bool today = m_day == now.date();
  return {today ? m_newSeen + m_reviewedToday : 0, std::min(MaxRunSize, due(now).total())};
}

// Counted from the reviews the day started with, so the limit holds still while they are done.
int TrainingDeck::newLimit(const QDateTime &now) const {
  const QDateTime dayEnd = endOfDay(now);
  int reviews = m_day == now.date() ? m_reviewedToday : 0;
  for (const Card &card : cards) {
    if (card.state == State::Learning || (card.state == State::Review && card.due < dayEnd))
      ++reviews;
  }
  int limit = std::clamp(MaxNewPerDay - reviews / ReviewsPerNewSong, MinNewPerDay, MaxNewPerDay);
  int answers = 0;
  int right = 0;
  for (const Card &card : cards) {
    answers += card.reviews;
    right += card.correct;
  }
  if (answers >= RetentionSample && 100 * right < StrugglingRetention * answers)
    limit = std::max(MinNewPerDay, limit / 2);
  return limit;
}

TrainingDeck::Stats TrainingDeck::stats() const {
  Stats stats;
  int reviews = 0;
  int correct = 0;
  for (const Card &card : cards) {
    ++stats.total;
    reviews += card.reviews;
    correct += card.correct;
    if (card.state == State::New)
      ++stats.newCards;
    else if (card.state == State::Learning)
      ++stats.learning;
    else if (card.intervalDays >= MatureDays)
      ++stats.mature;
    else
      ++stats.young;
  }
  if (reviews > 0)
    stats.retention = static_cast<int>(std::lround(100.0 * correct / reviews));
  if (stats.total > 0)
    stats.learned = static_cast<int>(std::lround(100.0 * (stats.young + stats.mature) / stats.total));
  return stats;
}

int TrainingDeck::newLeftToday(const QDateTime &now) const {
  return std::max(0, newLimit(now) - (m_day == now.date() ? m_newSeen : 0));
}

void TrainingDeck::countReview(const QDate &today, bool wasNew) {
  if (m_day != today) {
    m_day = today;
    m_newSeen = 0;
    m_reviewedToday = 0;
  }
  if (wasNew)
    ++m_newSeen;
  else
    ++m_reviewedToday;
}

void TrainingDeck::shuffleNewCards() {
  QList<qsizetype> positions;
  QList<Card> fresh;
  for (qsizetype i = 0; i < cards.size(); ++i) {
    if (cards[i].state == State::New) {
      positions.append(i);
      fresh.append(cards[i]);
    }
  }
  std::shuffle(fresh.begin(), fresh.end(), *QRandomGenerator::global());
  for (qsizetype i = 0; i < positions.size(); ++i)
    cards[positions[i]] = fresh[i];
}

// Files from before the shared quiz hold a bare list of decks, each with its own quiz: the first one becomes the
// shared quiz, the others are left to delete.
TrainingDecks TrainingDecks::fromJson(const QByteArray &json) {
  const QJsonDocument document = QJsonDocument::fromJson(json);
  const QJsonObject file = document.object();
  TrainingDecks decks;
  decks.quizId = file.value("quizId").toInt();
  for (const QJsonValue &quiz : file.value("staleQuizIds").toArray())
    decks.staleQuizIds.append(quiz.toInt());
  const QJsonArray list = document.isArray() ? document.array() : file.value("decks").toArray();
  for (const QJsonValue &value : list) {
    const QJsonObject deck = value.toObject();
    decks.m_decks.append(TrainingDeck::fromJson(deck));
    const int ownQuiz = deck.value("quizId").toInt();
    if (ownQuiz <= 0)
      continue;
    if (decks.quizId <= 0)
      decks.quizId = ownQuiz;
    else
      decks.staleQuizIds.append(ownQuiz);
  }
  return decks;
}

QByteArray TrainingDecks::toJson() const {
  QJsonArray list;
  for (const TrainingDeck &deck : m_decks)
    list.append(deck.toJson());
  QJsonArray stale;
  for (const int quiz : staleQuizIds)
    stale.append(quiz);
  const QJsonObject file{{"quizId", quizId}, {"staleQuizIds", stale}, {"decks", list}};
  return QJsonDocument(file).toJson(QJsonDocument::Compact);
}

TrainingDeck *TrainingDecks::find(const QString &id) {
  const auto it = std::find_if(m_decks.begin(), m_decks.end(), isDeck(id));
  return it == m_decks.end() ? nullptr : &*it;
}

const TrainingDeck *TrainingDecks::find(const QString &id) const {
  const auto it = std::find_if(m_decks.cbegin(), m_decks.cend(), isDeck(id));
  return it == m_decks.cend() ? nullptr : &*it;
}

TrainingDeck &TrainingDecks::create(const QString &name, const QDateTime &now) {
  TrainingDeck deck;
  deck.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
  deck.name = name;
  deck.created = now;
  m_decks.append(deck);
  return m_decks.last();
}

void TrainingDecks::remove(const QString &id) {
  m_decks.removeIf([&id](const TrainingDeck &deck) { return deck.id == id; });
}
