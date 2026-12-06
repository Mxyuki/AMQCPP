#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QList>
#include <QMap>
#include <QSet>
#include <optional>
#include <QString>

#include "Avatar.h"
#include "CdnImage.h"
#include "QuizRules.h"
#include "SongInfo.h"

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
    // Where the anime of the song stands on the player's list: 0 when it isn't there.
    int listStatus = 0;
    // Big games (ranked) split the players into groups of a few seats; 0 when there are none.
    int group = 0;
    // The answer of the last song revealed, kept while the next song plays.
    QString lastAnswer;
    bool lastKnown = false;
    bool lastCorrect = false;
    // How the avatar stands: thinking while guessing, waiting once answered, then right, wrong or confused.
    CdnImage::Pose pose = CdnImage::Pose::Base;
    QString background;
    // The hints the player bought this round, shown on their seat.
    QSet<QuizRules::HintId> usedHints;
  };

  // One of the anime offered in multiple choice.
  struct Choice {
    QString english;
    QString romaji;
  };

  // The team a player made or joined for a themed quiz, shown with its code so friends can join it.
  struct ThemedTeam {
    QString code;
    bool isHost = false;
    bool isPublic = false;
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

  struct Result {
    Outcome outcome = Outcome::Ignored;
    QJsonObject lobbyInfo;
  };

  // The settings are the room's, from the lobby: "Game Starting" does not repeat them.
  static Quiz fromJson(const QJsonObject &starting, const QJsonObject &settings, const QString &selfName);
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
  SongInfo song;
  Media media;
  QString gameMode;
  std::optional<ThemedTeam> themedTeam;
  QuizRules rules;
  HintRound hint;
  // The anime to pick from in multiple choice (the room's mode or the hint); empty when answers are typed.
  QList<Choice> choices;

  bool isThemed() const { return gameMode == QLatin1String("Themed"); }
  bool isDaily() const { return isThemed() || gameMode == QLatin1String("Ranked"); }
  int teamOf(const QString &name) const;
  int selfGroup() const;
  int groupCount() const;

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
  void applyGroups(const QJsonObject &groupMap);
  void dropMissingPlayers(const QJsonArray &results);
  Result applyThemedTeam(const QString &message, const QJsonObject &data);
  void markHintUsers(const QJsonObject &data);
  void showEndPoses(const QJsonArray &resultStates);
  void setChoices(const QJsonValue &names);
  Media mediaOf(const QJsonObject &songInfo, double startSeconds) const;

  QString m_selfName;
};
