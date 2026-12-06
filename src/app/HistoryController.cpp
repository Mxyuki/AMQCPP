#include "HistoryController.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QVariantMap>

namespace {

constexpr auto HistoryFileName = "history.json";

QString historyPath() {
  const QString folder = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
  return QDir(folder).filePath(QString::fromLatin1(HistoryFileName));
}

QVariantMap songToVariant(const GameHistory::Song &song) {
  const SongInfo &info = song.info;
  return {{"annSongId", info.annSongId}, {"animeEnglish", info.animeEnglish}, {"animeRomaji", info.animeRomaji},
          {"name", info.name},           {"artist", info.artist},             {"kind", info.kind},
          {"number", info.number},       {"answer", song.answer},             {"correct", song.correct}};
}

}  // namespace

HistoryController::HistoryController(QObject *parent) : QObject(parent) {
  QFile file(historyPath());
  if (file.open(QIODevice::ReadOnly))
    m_history = GameHistory::fromJson(file.readAll());
}

QVariantList HistoryController::games() const {
  QVariantList result;
  for (const GameHistory::Game &game : m_history.games()) {
    QVariantList songs;
    for (const GameHistory::Song &song : game.songs)
      songs.append(songToVariant(song));
    result.append(QVariantMap{{"played", game.played},
                              {"roomName", game.roomName},
                              {"correct", game.correctCount()},
                              {"total", static_cast<int>(game.songs.size())},
                              {"songs", songs}});
  }
  return result;
}

void HistoryController::clear() {
  m_history.clear();
  store();
  emit changed();
}

QString HistoryController::exportText(int index) const {
  const QList<GameHistory::Game> &games = m_history.games();
  if (index >= games.size())
    return {};
  return QString::fromUtf8(GameHistory::exportJson(index < 0 ? games : QList<GameHistory::Game>{games.at(index)}));
}

void HistoryController::add(const GameHistory::Game &game) {
  m_history.add(game);
  store();
  emit changed();
}

void HistoryController::store() const {
  QDir().mkpath(QFileInfo(historyPath()).absolutePath());
  QFile file(historyPath());
  if (file.open(QIODevice::WriteOnly))
    file.write(m_history.toJson());
}

QList<SongInfo> HistoryController::songsOf(int gameIndex) const {
  QList<SongInfo> songs;
  if (gameIndex < 0 || gameIndex >= m_history.games().size())
    return songs;
  for (const GameHistory::Song &song : m_history.games().at(gameIndex).songs)
    songs.append(song.info);
  return songs;
}
