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
  return {{"animeEnglish", song.animeEnglish}, {"animeRomaji", song.animeRomaji}, {"name", song.name},
          {"artist", song.artist},             {"kind", song.kind},               {"number", song.number},
          {"answer", song.answer},             {"correct", song.correct}};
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
