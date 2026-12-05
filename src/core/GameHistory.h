#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QString>

// The last games played on this device: each song that played, what the player answered and whether it was right.
class GameHistory {
public:
  static constexpr int MaxGames = 50;

  struct Song {
    QString animeEnglish;
    QString animeRomaji;
    QString name;
    QString artist;
    int kind = 0;
    int number = 0;
    QString answer;
    bool correct = false;
  };

  struct Game {
    QDateTime played;
    QString roomName;
    QList<Song> songs;

    int correctCount() const;
  };

  static GameHistory fromJson(const QByteArray &json);
  QByteArray toJson() const;

  const QList<Game> &games() const { return m_games; }
  // The newest game comes first; the oldest drop off past MaxGames.
  void add(const Game &game);
  void clear() { m_games.clear(); }

private:
  QList<Game> m_games;
};
