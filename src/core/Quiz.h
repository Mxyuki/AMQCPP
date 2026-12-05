#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QList>
#include <QMap>
#include <optional>
#include <QString>

#include "Avatar.h"

// A running quiz: whose turn it is to guess, what everybody answered, who scored, and the song to play next.
class Quiz {
public:
  enum class Phase { Loading, Guessing, Answers, Reveal, Over };
  enum class Outcome { Ignored, Updated, MediaReady, SongStarted, Finished, JoinedGame, Resuming };

  struct Player {
    int id = -1;
    QString name;
    int level = 0;
    Avatar avatar;
    int score = 0;
    bool answered = false;
    bool answerShown = false;
    QString answer;
    bool resultKnown = false;
    bool correct = false;
    bool inGame = true;
    int team = 0;
  };

  // The files of one song, by resolution: 0 is audio only, 480 and 720 are video.
  struct Media {
    int songId = -1;
    QMap<int, QString> files;
    bool encrypted = false;
    double playLength = 0;
    double startPercent = 0;
    double startSeconds = 0;
    double playbackSpeed = 1;
  };

  struct Song {
    QString animeEnglish;
    QString animeRomaji;
    QString name;
    QString artist;
    int kind = 0;
    int number = 0;
  };

  struct Result {
    Outcome outcome = Outcome::Ignored;
    QJsonObject lobbyInfo;
  };

  static Quiz fromJson(const QJsonObject &starting, const QString &selfName);
  // A game that is already running: what the server sends to someone who joins it.
  static Quiz fromRunning(const QJsonObject &joined, const QString &selfName);

  Phase phase = Phase::Loading;
  int songNumber = 0;
  int songTotal = 0;
  double guessSeconds = 0;
  bool skipGuessing = true;
  bool skipReplay = true;
  bool quizJoin = false;
  bool joiningGame = false;
  double elapsedSeconds = 0;
  std::optional<Media> upcoming;
  bool returnVoteActive = false;
  double returnVoteSeconds = 0;
  // AMQ pauses after the song that is playing; any player can then end the pause, after a short countdown.
  bool paused = false;
  double resumeSeconds = 0;
  QList<Player> players;
  Song song;
  Media media;

  int teamOf(const QString &name) const;

  Result apply(const QString &message, const QJsonValue &data);

private:
  Player *playerById(int id);
  Result applyRound(const QString &message, const QJsonValue &data);
  void startRound(const QJsonObject &data);
  void showAnswers(const QJsonArray &answers);
  void showResults(const QJsonObject &results);
  void markAnswered(const QJsonArray &groups);
  void shareTeamAnswer(const QJsonObject &data);
  void setMedia(const QJsonObject &data);
  void addLatePlayers(const QJsonArray &players);
  Media mediaOf(const QJsonObject &songInfo, double startSeconds) const;

  QString m_selfName;
};
