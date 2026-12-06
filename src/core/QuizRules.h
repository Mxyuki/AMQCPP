#pragma once

#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QSet>
#include <QString>

#include "SongInfo.h"

// How a room scores, from its settings: plain count, hints, speed, lives or boss, and what each hint costs.
struct QuizRules {
  enum class ScoreType { Count = 1, Hint, Speed, Lives, Boss };
  // AMQ's hint ids (quizHintController.js).
  enum class HintId { Name = 1, Info, MultipleChoice, TinyVideo, BlurVideo, Audio };

  ScoreType scoreType = ScoreType::Count;
  int lives = 0;
  bool multipleChoice = false;
  int songPoints = 1;
  QMap<HintId, int> hintCosts;
  // The guess mode already gives what these hints would: the song is heard, the video already tiny or blurred.
  bool audioGuessed = true;
  bool tinyVideoGuessed = false;
  bool blurVideoGuessed = false;

  static QuizRules fromSettings(const QJsonObject &settings, bool multipleChoice);

  bool hints() const { return scoreType == ScoreType::Hint; }
  bool livesMode() const { return scoreType == ScoreType::Lives; }
  // The hints this room offers, in AMQ's order, without those its guess mode makes useless.
  QList<HintId> offeredHints() const;
};

// One round's hints: what the song is still worth, which hints were bought, and what they told.
struct HintRound {
  int songValue = 0;
  QSet<QuizRules::HintId> used;
  QString animeName;
  // The info hint tells the song as the reveal would, without the anime.
  SongInfo info;
  bool infoKnown = false;
  bool tinyVideo = false;
  bool blurVideo = false;

  // Applies a hint event the server sent; returns false when the command is not one of them.
  bool apply(const QString &command, const QJsonObject &data);
  // Rejoining a running game: the song's value and the hints already bought.
  void restore(const QJsonObject &hintState);
};
