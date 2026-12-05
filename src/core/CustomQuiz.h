#pragma once

#include <QJsonObject>
#include <QString>
#include <QVariantMap>

// A quiz a player built on AMQ from songs they picked, as the quiz browser lists it.
struct CustomQuiz {
  enum class Difficulty { Easy, Medium, Hard };

  static CustomQuiz fromJson(const QJsonObject &json);

  Difficulty difficultyLevel() const;

  int id = 0;
  QString name;
  QString creator;
  QString description;
  int songCount = 0;
  int likes = 0;
  int plays = 0;
  // The share of guesses players get right, in percent: the higher, the easier.
  int difficulty = 0;
  bool openings = false;
  bool endings = false;
  bool inserts = false;
};

// What "host custom quiz" needs: the quiz, solo or with others, and the rules AMQ lets a custom quiz pick.
struct CustomQuizRoom {
  static constexpr int MaxRoomNameLength = 20;

  static CustomQuizRoom fromVariant(const QVariantMap &form);

  // Field name to message; empty when the room can be opened.
  QVariantMap validate() const;
  QJsonObject toJson() const;

  int quizId = 0;
  bool solo = true;
  int answerType = 1;
  int scoreType = 1;
  QString roomName;
  QString password;
};
