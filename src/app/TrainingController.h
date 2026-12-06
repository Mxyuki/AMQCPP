#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QList>
#include <QSet>
#include <QUrl>
#include <QVariantList>

#include "SongRecords.h"
#include "TrainingDeck.h"

class HistoryController;
class LibraryController;

// Training decks, Anki style. A run is a private custom quiz on AMQ holding the songs due, in order, so playing it
// earns experience like any quiz. Every deck saves its runs into the same quiz, so training takes one quiz slot.
// After each game the deck learns from the answers given and the quiz is saved again with the next run; songs a game
// didn't reach stay due.
class TrainingController : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(QVariantList decks READ decks NOTIFY decksChanged)
  Q_PROPERTY(QString status READ status NOTIFY statusChanged)
  Q_PROPERTY(bool busy READ busy NOTIFY statusChanged)
  Q_PROPERTY(QString activeDeckId READ activeDeckId NOTIFY statusChanged)

public:
  static constexpr int MaxNameLength = 40;

  TrainingController(LibraryController *library, HistoryController *history, QObject *parent = nullptr);

  QVariantList decks() const;
  QString status() const { return m_status; }
  bool busy() const {
    return m_phase == Phase::FindingQuiz || m_phase == Phase::SavingToHost || m_phase == Phase::SavingAfterRun;
  }
  QString activeDeckId() const { return m_phase == Phase::Idle ? QString() : m_activeId; }

  Q_INVOKABLE QString createDeck(const QString &name);
  Q_INVOKABLE void renameDeck(const QString &deckId, const QString &name);
  // The last deck takes the training quiz on AMQ with it.
  Q_INVOKABLE void deleteDeck(const QString &deckId);
  Q_INVOKABLE void setRunSize(const QString &deckId, int runSize);
  Q_INVOKABLE void setNewPerDay(const QString &deckId, int newPerDay);
  // Each returns how many songs were new to the deck; importFile returns -1 when the file holds no song.
  Q_INVOKABLE int addLibraryResults(const QString &deckId);
  Q_INVOKABLE int addSong(const QString &deckId, int annSongId);
  Q_INVOKABLE int addGame(const QString &deckId, int gameIndex);
  Q_INVOKABLE int importFile(const QString &deckId, const QUrl &file);
  Q_INVOKABLE void removeSong(const QString &deckId, int annSongId);
  Q_INVOKABLE QVariantList cards(const QString &deckId) const;
  // Saves the next run as the deck's quiz, then opens a solo room playing it.
  Q_INVOKABLE void train(const QString &deckId);

  void recordReveal(const SongRecords::Play &play, bool counted);
  void finishGame();
  void leaveRoom();
  void handleCommand(const QString &name, const QJsonValue &data);
  void reset();

signals:
  void commandRequested(const QString &type, const QString &command, const QJsonObject &data);
  void hostRequested(const QVariantMap &form, const QString &quizName);
  // The quiz changed under the room playing it: the room should take it again.
  void quizRefreshRequested(int quizId);
  void decksChanged();
  void statusChanged();

private:
  enum class Phase { Idle, FindingQuiz, SavingToHost, Playing, SavingAfterRun };

  int addSongs(const QString &deckId, const QList<SongInfo> &songs);
  SongInfo known(const SongInfo &song) const;
  void receivePlayerQuizzes(const QJsonArray &quizzes);
  // Saves the pending run into the training quiz, or into a new one when there is none yet.
  void saveQuiz();
  void deleteQuiz(int quizId);
  void deleteStaleQuizzes();
  void receiveSave(const QJsonObject &payload);
  void setPhase(Phase phase, const QString &status = {});
  void store() const;

  LibraryController *m_library;
  HistoryController *m_history;
  TrainingDecks m_decks;
  Phase m_phase = Phase::Idle;
  QString m_activeId;
  QString m_status;
  QSet<int> m_run;
  QList<int> m_pendingRun;
  bool m_retriedAsNew = false;
  bool m_roomLeft = false;
};
