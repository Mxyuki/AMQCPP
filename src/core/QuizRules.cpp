#include "QuizRules.h"

#include <QJsonArray>
#include <QJsonValue>

namespace {

constexpr auto HintUsed = "quiz hint used";
constexpr auto NameHint = "quiz name hint";
constexpr auto SongHint = "quiz song hint";
constexpr auto TinyVideoHint = "quiz tiny video hint";
constexpr auto BlurVideoHint = "quiz blur video hint";
constexpr int DefaultSongPoints = 1;

struct CostKey {
  QuizRules::HintId id;
  const char *key;
};

constexpr CostKey CostKeys[] = {
    {QuizRules::HintId::Name, "nameCost"},
    {QuizRules::HintId::Info, "infoCost"},
    {QuizRules::HintId::MultipleChoice, "multipleChoiceCost"},
    {QuizRules::HintId::TinyVideo, "tinyVideoCost"},
    {QuizRules::HintId::BlurVideo, "blurVideoCost"},
    {QuizRules::HintId::Audio, "audioCost"},
};

}  // namespace

QuizRules QuizRules::fromSettings(const QJsonObject &settings, bool multipleChoice) {
  QuizRules rules;
  const int scoreType = settings.value("scoreType").toInt(int(ScoreType::Count));
  if (scoreType >= int(ScoreType::Count) && scoreType <= int(ScoreType::Boss))
    rules.scoreType = ScoreType(scoreType);
  rules.lives = settings.value("lives").toInt();
  rules.multipleChoice = multipleChoice;
  const QJsonObject setup = settings.value("hintSetup").toObject();
  rules.songPoints = setup.value("songPoints").toInt(DefaultSongPoints);
  for (const CostKey &cost : CostKeys)
    rules.hintCosts.insert(cost.id, setup.value(QLatin1String(cost.key)).toInt(1));
  const QJsonObject guessMode = settings.value("guessMode").toObject();
  rules.audioGuessed = guessMode.value("song").toBool(true);
  rules.tinyVideoGuessed = guessMode.value("tinyVideo").toBool();
  rules.blurVideoGuessed = guessMode.value("blurVideo").toBool();
  return rules;
}

QList<QuizRules::HintId> QuizRules::offeredHints() const {
  if (!hints())
    return {};
  QList<HintId> offered{HintId::Name, HintId::Info};
  if (!multipleChoice)
    offered.append(HintId::MultipleChoice);
  if (!tinyVideoGuessed)
    offered.append(HintId::TinyVideo);
  if (!blurVideoGuessed)
    offered.append(HintId::BlurVideo);
  if (!audioGuessed)
    offered.append(HintId::Audio);
  return offered;
}

bool HintRound::apply(const QString &command, const QJsonObject &data) {
  if (command == QLatin1String(HintUsed)) {
    used.insert(QuizRules::HintId(data.value("hintId").toInt()));
    songValue = data.value("songValue").toInt(songValue);
    return true;
  }
  if (command == QLatin1String(NameHint)) {
    animeName = data.value("hint").toString();
    return true;
  }
  if (command == QLatin1String(SongHint)) {
    info = SongInfo::fromReveal(data.value("songInfo").toObject());
    infoKnown = true;
    return true;
  }
  if (command == QLatin1String(TinyVideoHint)) {
    tinyVideo = true;
    blurVideo = false;
    return true;
  }
  if (command == QLatin1String(BlurVideoHint)) {
    blurVideo = true;
    tinyVideo = false;
    return true;
  }
  return false;
}

void HintRound::restore(const QJsonObject &hintState) {
  songValue = hintState.value("currentSongValue").toInt(songValue);
  for (const QJsonValue &id : hintState.value("usedHints").toArray())
    used.insert(QuizRules::HintId(id.toInt()));
}
