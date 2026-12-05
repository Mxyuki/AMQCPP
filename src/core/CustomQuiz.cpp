#include "CustomQuiz.h"

#include <QObject>

namespace {

// AMQ's own tiers for the share of right guesses.
constexpr int HardBelow = 25;
constexpr int MediumUpTo = 60;

// The quiz lists send their flags as 1 and 0.
bool flag(const QJsonObject &json, const char *key) {
  const QJsonValue value = json.value(QLatin1String(key));
  return value.isBool() ? value.toBool() : value.toInt() != 0;
}

}  // namespace

CustomQuiz CustomQuiz::fromJson(const QJsonObject &json) {
  CustomQuiz quiz;
  quiz.id = json.value("customQuizId").toInt();
  quiz.name = json.value("name").toString();
  quiz.creator = json.value("creatorName").toString();
  quiz.description = json.value("description").toString();
  quiz.songCount = json.value("songCount").toInt();
  quiz.likes = json.value("likes").toInt();
  quiz.plays = json.value("plays").toInt();
  quiz.difficulty = json.value("difficulty").toInt();
  quiz.openings = flag(json, "opIncluded");
  quiz.endings = flag(json, "edIncluded");
  quiz.inserts = flag(json, "inIncluded");
  return quiz;
}

CustomQuiz::Difficulty CustomQuiz::difficultyLevel() const {
  if (difficulty < HardBelow)
    return Difficulty::Hard;
  return difficulty <= MediumUpTo ? Difficulty::Medium : Difficulty::Easy;
}

CustomQuizRoom CustomQuizRoom::fromVariant(const QVariantMap &form) {
  CustomQuizRoom room;
  room.quizId = form.value("quizId").toInt();
  room.solo = form.value("solo", true).toBool();
  room.answerType = form.value("answerType", 1).toInt();
  room.scoreType = form.value("scoreType", 1).toInt();
  room.roomName = form.value("roomName").toString().trimmed();
  room.password = form.value("password").toString();
  return room;
}

QVariantMap CustomQuizRoom::validate() const {
  QVariantMap errors;
  if (solo)
    return errors;
  if (roomName.isEmpty())
    errors.insert("roomName", QObject::tr("Give the room a name."));
  else if (roomName.size() > MaxRoomNameLength)
    errors.insert("roomName", QObject::tr("The name can have 20 characters at most."));
  return errors;
}

QJsonObject CustomQuizRoom::toJson() const {
  return {{"quizId", quizId},
          {"soloRoom", solo},
          {"answerType", answerType},
          {"scoreType", scoreType},
          {"roomName", solo ? QString() : roomName},
          {"roomPassword", solo ? QString() : password}};
}
