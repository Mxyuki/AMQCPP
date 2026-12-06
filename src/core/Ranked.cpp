#include "Ranked.h"

#include <QTimeZone>

#include <algorithm>

namespace {

// Every region starts at the same local hour in its own time zone.
constexpr int StartHour = 20;
constexpr int StartMinute = 30;
constexpr int RestDayShifted = Qt::Thursday;
constexpr Ranked::Region Regions[] = {Ranked::Region::Central, Ranked::Region::West, Ranked::Region::East};

QTimeZone zoneOf(Ranked::Region region) {
  switch (region) {
    case Ranked::Region::West: return QTimeZone("America/Chicago");
    case Ranked::Region::East: return QTimeZone("Asia/Tokyo");
    case Ranked::Region::Central:
    default: return QTimeZone("Europe/Copenhagen");
  }
}

bool flagOf(const QJsonValue &value) {
  return value.isDouble() ? value.toInt() != 0 : value.toBool();
}

// Mirrors AMQ's own timer, which on a rest day moves a Thursday start to the next day.
QDateTime nextStart(Ranked::Region region, const QDateTime &now, bool restDay) {
  const QTimeZone zone = zoneOf(region);
  const QDateTime local = now.toTimeZone(zone);
  QDateTime start(local.date(), QTime(StartHour, StartMinute), zone);
  if (start < now)
    start = start.addDays(1);
  if (restDay && start.date().dayOfWeek() == RestDayShifted)
    start = start.addDays(1);
  return start;
}

}  // namespace

namespace Ranked {

Status Status::fromJson(const QJsonObject &json) {
  Status status;
  status.state = static_cast<State>(std::clamp(json.value("state").toInt(), static_cast<int>(State::Offline),
                                               static_cast<int>(State::ThemedFinished)));
  status.region = static_cast<Region>(std::clamp(json.value("serieId").toInt(1), 1, 3));
  const QJsonObject games = json.value("games").toObject();
  status.noviceOpen = flagOf(games.value("novice"));
  status.expertOpen = flagOf(games.value("expert"));
  return status;
}

bool Status::joinable() const {
  return state != State::Offline && state != State::ChampionshipOffline && state != State::RestDay &&
         state != State::ThemedOffline;
}

bool Status::themed() const {
  return state >= State::ThemedOffline;
}

bool Status::championship() const {
  return state >= State::ChampionshipOffline && state <= State::ChampionshipFinished;
}

bool Status::running() const {
  return state == State::Running || state == State::ChampionshipRunning || state == State::ThemedRunning;
}

bool Status::live() const {
  return running() || state == State::Lobby || state == State::ChampionshipLobby || state == State::ThemedLobby;
}

QList<Series> upcoming(const QDateTime &now, bool restDay) {
  QList<Series> series;
  for (const Region region : Regions)
    series.append({region, nextStart(region, now, restDay)});
  std::sort(series.begin(), series.end(), [](const Series &left, const Series &right) {
    return left.start < right.start;
  });
  return series;
}

QJsonObject joinRequest(Mode mode) {
  return {{"rankedTypeId", static_cast<int>(mode)}};
}

}  // namespace Ranked
