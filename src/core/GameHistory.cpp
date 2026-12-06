#include "GameHistory.h"

#include <QJsonArray>
#include <QJsonDocument>

#include <algorithm>

namespace {

constexpr auto ExportFormat = "amq-client/games";
constexpr int ExportVersion = 1;

QJsonObject songToJson(const GameHistory::Song &song) {
  QJsonObject json = song.info.toJson();
  json.insert("answer", song.answer);
  json.insert("correct", song.correct);
  return json;
}

GameHistory::Song songFromJson(const QJsonObject &json) {
  return {SongInfo::fromJson(json), json.value("answer").toString(), json.value("correct").toBool()};
}

QJsonObject gameToExportJson(const GameHistory::Game &game) {
  QJsonArray songs;
  for (int index = 0; index < game.songs.size(); ++index) {
    const GameHistory::Song &song = game.songs.at(index);
    QJsonObject json = song.info.toExportJson();
    json.insert("songNumber", index + 1);
    json.insert("answer", song.answer);
    json.insert("correct", song.correct);
    songs.append(json);
  }
  QJsonObject json{{"played", game.played.toUTC().toString(Qt::ISODate)},
                   {"roomName", game.roomName},
                   {"correct", game.correctCount()},
                   {"total", static_cast<int>(game.songs.size())},
                   {"songs", songs}};
  if (game.playerCount > 0)
    json.insert("players", game.playerCount);
  return json;
}

}  // namespace

int GameHistory::Game::correctCount() const {
  return static_cast<int>(std::count_if(songs.begin(), songs.end(), [](const Song &song) { return song.correct; }));
}

GameHistory GameHistory::fromJson(const QByteArray &json) {
  GameHistory history;
  for (const QJsonValue &entry : QJsonDocument::fromJson(json).array()) {
    const QJsonObject object = entry.toObject();
    Game game{QDateTime::fromString(object.value("played").toString(), Qt::ISODate),
              object.value("roomName").toString(),
              {},
              object.value("players").toInt()};
    for (const QJsonValue &song : object.value("songs").toArray())
      game.songs.append(songFromJson(song.toObject()));
    history.m_games.append(game);
  }
  return history;
}

QByteArray GameHistory::toJson() const {
  QJsonArray list;
  for (const Game &game : m_games) {
    QJsonArray songs;
    for (const Song &song : game.songs)
      songs.append(songToJson(song));
    list.append(QJsonObject{{"played", game.played.toUTC().toString(Qt::ISODate)},
                            {"roomName", game.roomName},
                            {"players", game.playerCount},
                            {"songs", songs}});
  }
  return QJsonDocument(list).toJson(QJsonDocument::Compact);
}

QByteArray GameHistory::exportJson(const QList<Game> &games) {
  QJsonArray list;
  for (const Game &game : games)
    list.append(gameToExportJson(game));
  const QJsonObject document{{"format", ExportFormat}, {"version", ExportVersion}, {"games", list}};
  return QJsonDocument(document).toJson(QJsonDocument::Indented);
}

void GameHistory::add(const Game &game) {
  m_games.prepend(game);
  if (m_games.size() > MaxGames)
    m_games.removeLast();
}
