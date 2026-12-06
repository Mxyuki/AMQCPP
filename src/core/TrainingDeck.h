#pragma once

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QString>

#include "SongInfo.h"

// Songs to learn, scheduled like flash cards. A new song comes in a few a day; a song guessed right comes back after
// a wait that grows with each right guess; a song missed comes back in the next run until it is guessed again. Even
// a song always guessed comes back, at most every MaxIntervalDays, so it isn't forgotten.
// The deck sets its own daily goal: fewer new songs on a day with many reviews, or while too many are missed.
class TrainingDeck {
public:
  enum class State { New, Learning, Review };

  static constexpr double StartEase = 2.5;
  static constexpr double MinEase = 1.3;
  static constexpr double LapseEasePenalty = 0.2;
  static constexpr int MaxIntervalDays = 120;
  // A song waiting this long between two runs counts as learned for good.
  static constexpr int MatureDays = 21;
  // A run is one AMQ custom quiz, which holds 250 songs at most: a day's songs fit in one game.
  static constexpr int MaxRunSize = 250;
  static constexpr int MaxNewPerDay = 20;
  static constexpr int MinNewPerDay = 5;
  // Each batch of this many reviews due takes one new song off the day.
  static constexpr int ReviewsPerNewSong = 10;
  // Below this share of right answers (in percent), new songs are halved until the deck catches up.
  static constexpr int StrugglingRetention = 80;
  static constexpr int RetentionSample = 20;

  struct Card {
    SongInfo song;
    State state = State::New;
    int intervalDays = 0;
    double ease = StartEase;
    int reviews = 0;
    int correct = 0;
    int lapses = 0;
    QDateTime due;
    QDateTime lastReview;
  };

  // What runs still hold today.
  struct Due {
    int newCards = 0;
    int learning = 0;
    int review = 0;
    int total() const { return newCards + learning + review; }
  };

  // Today's goal: the songs done today and those still due.
  struct Goal {
    int done = 0;
    int left = 0;
    int total() const { return done + left; }
  };

  struct Stats {
    int total = 0;
    int newCards = 0;
    int learning = 0;
    int young = 0;
    int mature = 0;
    // Right guesses among every answer given in training, in percent; -1 before the first.
    int retention = -1;
    // Songs past the learning stage, in percent of the deck.
    int learned = 0;
  };

  // "new", "learning" or "review".
  static QString stateName(State state);
  static TrainingDeck fromJson(const QJsonObject &json);
  QJsonObject toJson() const;
  // The custom quiz AMQ plays for a run: the songs in this order, one after the other.
  static QJsonObject quizSave(const QString &name, const QList<int> &annSongIds);

  // Adds the songs the deck doesn't hold yet; returns how many were added.
  int add(const QList<SongInfo> &songs);
  void remove(int annSongId);
  const Card *find(int annSongId) const;
  // Fills in what an imported song lacked (names, files) once the library knows it.
  void complete(const SongInfo &song);

  // The answer given to the song in a run.
  void review(int annSongId, bool correct, const QDateTime &now);
  // The songs of the next run, in the order to play them: missed songs first, then the most overdue, then new ones.
  QList<int> nextRun(const QDateTime &now) const;
  Due due(const QDateTime &now) const;
  Goal goal(const QDateTime &now) const;
  // How many new songs today brings, set from the reviews due and how well the deck is known.
  int newLimit(const QDateTime &now) const;
  Stats stats() const;

  QString id;
  QString name;
  QDateTime created;
  QList<Card> cards;

private:
  int newLeftToday(const QDateTime &now) const;
  void countReview(const QDate &today, bool wasNew);
  void shuffleNewCards();

  QDate m_day;
  int m_newSeen = 0;
  int m_reviewedToday = 0;
};

// Every deck of the player, kept in one file, and the one custom quiz on AMQ that every run is saved into: a quiz
// slot is scarce, so the decks share it.
class TrainingDecks {
public:
  static TrainingDecks fromJson(const QByteArray &json);
  QByteArray toJson() const;

  QList<TrainingDeck> &decks() { return m_decks; }
  const QList<TrainingDeck> &decks() const { return m_decks; }
  TrainingDeck *find(const QString &id);
  const TrainingDeck *find(const QString &id) const;
  TrainingDeck &create(const QString &name, const QDateTime &now);
  void remove(const QString &id);

  int quizId = 0;
  // Quizzes of older versions, one per deck, to delete on AMQ.
  QList<int> staleQuizIds;

private:
  QList<TrainingDeck> m_decks;
};
