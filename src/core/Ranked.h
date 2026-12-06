#pragma once

#include <QDateTime>
#include <QJsonObject>
#include <QList>

// The daily ranked game, or the themed quiz on its days: its state as the server reports it, and when each of the
// three regional series starts.
namespace Ranked {

enum class State {
  Offline = 0,
  Lobby,
  Running,
  Finished,
  ChampionshipOffline,
  ChampionshipLobby,
  ChampionshipRunning,
  ChampionshipFinished,
  RestDay,
  ThemedOffline,
  ThemedLobby,
  ThemedRunning,
  ThemedFinished
};

enum class Mode { Novice = 1, Expert = 2 };

enum class Region { Central = 1, West = 2, East = 3 };

struct Status {
  State state = State::Offline;
  Region region = Region::Central;
  bool noviceOpen = false;
  bool expertOpen = false;

  static Status fromJson(const QJsonObject &json);

  bool joinable() const;
  bool themed() const;
  bool championship() const;
  bool running() const;
  // A game is open in the lobby or already playing: the series that is on has no countdown.
  bool live() const;
};

struct Series {
  Region region;
  QDateTime start;
};

// The next start of every region after this moment, soonest first.
QList<Series> upcoming(const QDateTime &now, bool restDay);
QJsonObject joinRequest(Mode mode);

}  // namespace Ranked
