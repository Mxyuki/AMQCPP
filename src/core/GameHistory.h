#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QString>

#include "SongInfo.h"

// The last games played on this device: each song that played, what the player answered and whether it was right.
class GameHistory {
public:
  static constexpr int MaxGames = 50;

  struct Song {
    SongInfo info;
    QString answer;
    bool correct = false;
  };

  struct Game {
    QDateTime played;
    QString roomName;
    QList<Song> songs;
    // Everyone who played, the player included; 0 in games saved before it was counted.
    int playerCount = 0;

    int correctCount() const;
  };

  static GameHistory fromJson(const QByteArray &json);
  QByteArray toJson() const;
  // Games as a file to share or to read with other tools: every song with its ids, links and the answer given.
  static QByteArray exportJson(const QList<Game> &games);

  const QList<Game> &games() const { return m_games; }
  // The newest game comes first; the oldest drop off past MaxGames.
  void add(const Game &game);
  void clear() { m_games.clear(); }

private:
  QList<Game> m_games;
};
