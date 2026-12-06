#pragma once

#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

#include <optional>

#include "Avatar.h"

// The room we are in: who is playing, who is watching, who hosts. Kept up to date by the lobby messages of the server.
class Lobby {
public:
  struct Participant {
    int id = -1;
    QString name;
    int level = 0;
    bool ready = false;
    int team = 0;
    Avatar avatar;
  };

  // What a server message means for the room, so the chat can say it in words.
  struct Event {
    enum class Kind { Joined, Left, Kicked, StartedWatching, StoppedWatching, BecamePlayer, BecameSpectator, NewHost };

    Kind kind;
    QString name;
  };

  // A themed quiz is played in small teams that players make in the lobby and join with a code.
  struct ThemedTeam {
    QString code;
    QString hostName;
    QStringList members;
    int maxSize = 0;
    bool isPublic = false;
  };

  enum class Outcome { Ignored, Updated, Started, Ended, Pinged };

  struct Result {
    Outcome outcome = Outcome::Ignored;
    QList<Event> events;
    QString endReason;
  };

  static Lobby fromJson(const QJsonObject &info, const QString &selfName);

  int gameId = 0;
  QString roomName;
  QString hostName;
  int capacity = 0;
  bool isSolo = false;
  bool started = false;
  int teamCount = 0;
  bool skipGuessing = true;
  bool skipReplay = true;
  bool quizJoin = false;
  // A community room plays a custom quiz instead of picking songs from the settings.
  bool communityMode = false;
  QString customQuizName;
  // "Ranked" and "Themed" are the daily games: no host, no ready, and the game starts at a set time.
  QString gameMode;
  QDateTime closeTime;
  std::optional<ThemedTeam> themedTeam;
  QJsonObject settings;
  QList<Participant> players;
  QList<Participant> spectators;

  bool isHost() const { return !selfName.isEmpty() && hostName == selfName; }
  bool isRanked() const { return gameMode == QLatin1String("Ranked"); }
  bool isThemed() const { return gameMode == QLatin1String("Themed"); }
  bool isDaily() const { return isRanked() || isThemed(); }
  bool isSpectator() const { return findSpectator(selfName) != nullptr; }
  bool isReady() const;
  int selfTeam() const;
  int readyCount() const;
  // Players, other than the host, who haven't said they are ready.
  int waitingCount() const;
  const Participant *findPlayer(const QString &name) const;
  const Participant *findSpectator(const QString &name) const;

  Result apply(const QString &message, const QJsonObject &data);

private:
  Participant *playerById(int id);
  Result applyPlayerEvent(const QString &message, const QJsonObject &data);
  Result applySpectatorEvent(const QString &message, const QJsonObject &data);
  void addPlayer(const QJsonObject &json);
  void addSpectator(const QJsonObject &json);
  bool removePlayer(const QString &name);
  bool removeSpectator(const QString &name);
  void applySettings(const QJsonObject &changes);
  void applyTeam(const QJsonObject &data);
  void applyThemedTeam(const QJsonObject &description);

  QString selfName;
};
