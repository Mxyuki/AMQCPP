#include "GameHistory.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>

namespace {

QJsonObject songToJson(const GameHistory::Song &song) {
  return {{"animeEnglish", song.animeEnglish}, {"animeRomaji", song.animeRomaji}, {"name", song.name},
          {"artist", song.artist},             {"kind", song.kind},               {"number", song.number},
          {"answer", song.answer},             {"correct", song.correct}};
}

GameHistory::Song songFromJson(const QJsonObject &json) {
  return {json.value("animeEnglish").toString(), json.value("animeRomaji").toString(), json.value("name").toString(),
          json.value("artist").toString(),       json.value("kind").toInt(),           json.value("number").toInt(),
          json.value("answer").toString(),       json.value("correct").toBool()};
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
              {}};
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
    list.append(QJsonObject{
        {"played", game.played.toString(Qt::ISODate)}, {"roomName", game.roomName}, {"songs", songs}});
  }
  return QJsonDocument(list).toJson(QJsonDocument::Compact);
}

void GameHistory::add(const Game &game) {
  m_games.prepend(game);
  if (m_games.size() > MaxGames)
    m_games.removeLast();
}
