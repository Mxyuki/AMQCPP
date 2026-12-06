#include "Quiz.h"

#include <QJsonArray>
#include <QSet>

#include <algorithm>

namespace {

constexpr auto QuizReady = "quiz ready";
constexpr auto NextVideoInfo = "quiz next video info";
constexpr auto PlayNextSong = "play next song";
constexpr auto PlayerAnswered = "player answered";
constexpr auto GuessPhaseOver = "guess phase over";
constexpr auto PlayerAnswers = "player answers";
constexpr auto AnswerResults = "answer results";
constexpr auto EndResult = "quiz end result";
constexpr auto QuizOver = "quiz over";
constexpr auto NoPlayers = "quiz no players";
constexpr auto FatalError = "quiz fatal error";
constexpr auto PlayerLeft = "Player Left";
constexpr auto TeamAnswer = "team member answer";
constexpr auto LateJoin = "player late join";
constexpr auto LateJoinTriggered = "late join triggered";
constexpr auto ReturnVoteStart = "return lobby vote start";
constexpr auto ReturnVoteResult = "return lobby vote result";
constexpr auto PauseTriggered = "quiz pause triggered";
constexpr auto SetupThemedTeam = "setup themed team";
constexpr auto ThemedPublicState = "update themed public state";
constexpr auto ShowTeamCode = "show quiz team code";
constexpr auto UnpauseTriggered = "quiz unpause triggered";
constexpr auto PlayerHintUsed = "quiz player hint used";
constexpr auto BossMultipleChoice = "quiz boss multiple choice";
constexpr double PercentToFraction = 100.0;
constexpr double MillisecondsPerSecond = 1000.0;
constexpr int StateLoading = 1;
constexpr int StateWaitingForReady = 2;
constexpr int StateGuess = 3;
constexpr int StateAnswer = 4;
constexpr int StateShowAnswer = 5;
constexpr int StateEnd = 6;
constexpr int StateWaitingBuffering = 7;
constexpr int StateWaitingAnswers = 8;
constexpr int StatePause = 10;
constexpr int StateExtraGuess = 15;

CdnImage::Pose poseOf(const QJsonValue &value, CdnImage::Pose fallback) {
  const int pose = value.toInt();
  if (pose < int(CdnImage::Pose::Base) || pose > int(CdnImage::Pose::Confused))
    return fallback;
  return CdnImage::Pose(pose);
}

Quiz::Player playerOf(const QJsonObject &json) {
  Quiz::Player player;
  player.id = json.value("gamePlayerId").toInt(-1);
  player.name = json.value("name").toString();
  player.level = json.value("level").toInt();
  player.score = json.value("score").toInt();
  player.inGame = json.value("inGame").toBool(true);
  player.team = json.value("teamNumber").toInt(0);
  if (json.contains("answer") && !json.value("answer").isNull()) {
    player.answer = json.value("answer").toString();
    player.answered = !player.answer.isEmpty();
    player.answerShown = true;
  }
  if (json.contains("correct") && !json.value("correct").isNull()) {
    player.correct = json.value("correct").toBool();
    player.resultKnown = true;
  }
  const QJsonObject avatarInfo = json.value("avatarInfo").toObject();
  player.avatar = Avatar::fromJson(avatarInfo.value("avatar").toObject());
  player.background = avatarInfo.value("background").toObject().value("backgroundVert").toString();
  player.pose = poseOf(json.value("pose"), CdnImage::Pose::Base);
  for (const QJsonValue &hintId : json.value("usedHints").toArray())
    player.usedHints.insert(QuizRules::HintId(hintId.toInt()));
  return player;
}

// A themed quiz starts with the team made in the lobby, if any.
std::optional<Quiz::ThemedTeam> themedTeamOf(const QJsonObject &extraInfo, const QString &selfName) {
  const QString code = extraInfo.value("teamCode").toString();
  if (code.isEmpty())
    return std::nullopt;
  return Quiz::ThemedTeam{code, extraInfo.value("teamHostName").toString() == selfName,
                          extraInfo.value("teamPublic").toBool()};
}

Quiz::Result updated() {
  return {Quiz::Outcome::Updated, {}};
}

Quiz::Phase phaseOf(int state) {
  switch (state) {
    case StateGuess:
    case StateExtraGuess: return Quiz::Phase::Guessing;
    case StateAnswer:
    case StateWaitingAnswers: return Quiz::Phase::Answers;
    case StateShowAnswer: return Quiz::Phase::Reveal;
    case StateEnd: return Quiz::Phase::Over;
    case StateLoading:
    case StateWaitingForReady:
    case StateWaitingBuffering:
    default: return Quiz::Phase::Loading;
  }
}

// Multiple choice is the room's mode, or only the teams' ("multipleChoiceInTeam").
bool multipleChoiceOf(const QJsonObject &payload) {
  return payload.value("multipleChoice").toBool() || payload.value("multipleChoiceInTeam").toBool();
}

}  // namespace

Quiz Quiz::fromJson(const QJsonObject &starting, const QJsonObject &settings, const QString &selfName) {
  Quiz quiz;
  quiz.m_selfName = selfName;
  quiz.rules = QuizRules::fromSettings(settings, multipleChoiceOf(starting));
  quiz.hint.songValue = quiz.rules.songPoints;
  for (const QJsonValue &player : starting.value("players").toArray())
    quiz.players.append(playerOf(player.toObject()));
  quiz.applyGroups(starting.value("groupSlotMap").toObject());
  quiz.themedTeam = themedTeamOf(starting.value("extraInfo").toObject(), selfName);
  return quiz;
}

Quiz Quiz::fromRunning(const QJsonObject &joined, const QString &selfName) {
  const QJsonObject state = joined.value("quizState").toObject();
  Quiz quiz;
  quiz.m_selfName = selfName;
  for (const QJsonValue &player : state.value("players").toArray())
    quiz.players.append(playerOf(player.toObject()));
  quiz.applyGroups(state.value("groupSlotMap").toObject());
  quiz.gameMode = joined.value("settings").toObject().value("gameMode").toString();
  quiz.rules = QuizRules::fromSettings(joined.value("settings").toObject(), multipleChoiceOf(joined));
  quiz.hint.songValue = quiz.rules.songPoints;
  quiz.hint.restore(joined.value("hintState").toObject());
  quiz.setChoices(state.value("multipleChoiceNames"));
  quiz.themedTeam = themedTeamOf(joined.value("extraInfo").toObject(), selfName);

  quiz.songNumber = state.value("songNumber").toInt();
  quiz.songTotal = state.value("totalSongNumbers").toInt();
  quiz.guessSeconds = state.value("guessTime").toDouble() + state.value("extraGuessTime").toDouble();
  quiz.elapsedSeconds = state.value("songTimer").toDouble();
  quiz.phase = phaseOf(state.value("state").toInt());
  quiz.paused = state.value("pauseTriggered").toBool() ||
                (state.value("state").toInt() == StatePause && !state.value("inPauseEndTransition").toBool());
  quiz.quizJoin = joined.value("settings").toObject().value("modifiers").toObject().value("quizJoin").toBool();

  const QJsonObject info = state.value("songInfo").toObject();
  if (info.contains("videoInfo")) {
    // The video starts where the others are: the time already played into the song.
    const bool playing = quiz.phase == Phase::Guessing || quiz.phase == Phase::Answers;
    quiz.media = quiz.mediaOf(info, playing ? quiz.elapsedSeconds : 0);
  }
  if (info.contains("animeNames"))
    quiz.song = SongInfo::fromReveal(info);
  const QJsonObject next = state.value("nextVideoInfo").toObject();
  if (next.contains("videoInfo"))
    quiz.upcoming = quiz.mediaOf(next, 0);
  return quiz;
}

int Quiz::selfGroup() const {
  for (const Player &player : players) {
    if (player.name == m_selfName)
      return player.group;
  }
  return 0;
}

int Quiz::groupCount() const {
  int count = 0;
  for (const Player &player : players)
    count = std::max(count, player.group);
  return count;
}

Quiz::Player *Quiz::playerById(int id) {
  for (Player &player : players) {
    if (player.id == id)
      return &player;
  }
  return nullptr;
}

Quiz::Result Quiz::apply(const QString &message, const QJsonValue &value) {
  const QJsonObject data = value.toObject();
  if (message == QLatin1String(QuizOver)) {
    phase = Phase::Over;
    return {Outcome::Finished, data};
  }
  if (message == QLatin1String(NoPlayers) || message == QLatin1String(FatalError)) {
    phase = Phase::Over;
    return {Outcome::Finished, {}};
  }
  if (message == QLatin1String(QuizReady)) {
    songTotal = data.value("numberOfSongs").toInt();
    songNumber = 0;
    return updated();
  }
  if (message == QLatin1String(ReturnVoteStart)) {
    returnVoteActive = true;
    returnVoteSeconds = data.value("voteDuration").toDouble();
    return updated();
  }
  if (message == QLatin1String(ReturnVoteResult)) {
    returnVoteActive = false;
    if (data.value("passed").toBool())
      paused = false;
    return updated();
  }
  if (message == QLatin1String(PauseTriggered)) {
    paused = true;
    return updated();
  }
  if (message == QLatin1String(UnpauseTriggered)) {
    paused = false;
    resumeSeconds = data.value("doCountDown").toBool()
                        ? data.value("countDownLength").toDouble() / MillisecondsPerSecond : 0;
    return {Outcome::Resuming, {}};
  }
  if (message == QLatin1String(SetupThemedTeam) || message == QLatin1String(ThemedPublicState) ||
      message == QLatin1String(ShowTeamCode))
    return applyThemedTeam(message, data);
  if (message == QLatin1String(PlayerLeft)) {
    if (Player *player = playerById(data.value("player").toObject().value("gamePlayerId").toInt(-1))) {
      player->inGame = false;
      player->pose = CdnImage::Pose::Base;
    }
    return updated();
  }
  return applyRound(message, value);
}

Quiz::Result Quiz::applyRound(const QString &message, const QJsonValue &value) {
  const QJsonObject data = value.toObject();
  if (message == QLatin1String(LateJoinTriggered)) {
    joiningGame = true;
    return updated();
  }
  if (message == QLatin1String(LateJoin)) {
    const QJsonObject newcomer = data.value("newPlayer").toObject();
    addLatePlayers(QJsonArray{newcomer});
    applyGroups(data.value("groupMap").toObject());
    const bool isSelf = newcomer.value("name").toString() == m_selfName;
    joiningGame = false;
    return isSelf ? Result{Outcome::JoinedGame, {}} : updated();
  }
  if (message == QLatin1String(NextVideoInfo)) {
    setMedia(data);
    return {Outcome::MediaReady, {}};
  }
  if (message == QLatin1String(PlayNextSong)) {
    startRound(data);
    return {Outcome::SongStarted, {}};
  }
  if (message == QLatin1String(PlayerAnswered)) {
    markAnswered(value.toArray());
    return updated();
  }
  if (message == QLatin1String(TeamAnswer)) {
    shareTeamAnswer(data);
    return updated();
  }
  if (message == QLatin1String(GuessPhaseOver)) {
    phase = Phase::Answers;
    return updated();
  }
  if (message == QLatin1String(PlayerAnswers)) {
    showAnswers(data.value("answers").toArray());
    return updated();
  }
  if (message == QLatin1String(AnswerResults)) {
    showResults(data);
    return updated();
  }
  if (hint.apply(message, data))
    return updated();
  if (message == QLatin1String(PlayerHintUsed)) {
    markHintUsers(data);
    return updated();
  }
  if (message == QLatin1String(BossMultipleChoice)) {
    setChoices(data.value("multipleChoiceNames"));
    return updated();
  }
  if (message == QLatin1String(EndResult)) {
    phase = Phase::Over;
    showEndPoses(data.value("resultStates").toArray());
    return updated();
  }
  return {};
}

Quiz::Result Quiz::applyThemedTeam(const QString &message, const QJsonObject &data) {
  if (message == QLatin1String(ThemedPublicState)) {
    if (themedTeam)
      themedTeam->isPublic = data.value("publicState").toBool();
    return updated();
  }
  const QString code = data.value("teamCode").toString();
  if (code.isEmpty()) {
    themedTeam.reset();
    return updated();
  }
  // Whoever sets a team up during the quiz is its host; a code shown later keeps what we knew.
  const bool madeHere = message == QLatin1String(SetupThemedTeam);
  ThemedTeam team = themedTeam.value_or(ThemedTeam{});
  team.code = code;
  team.isHost = team.isHost || madeHere;
  themedTeam = team;
  return updated();
}

// The server sends the groups whole: a player missing from the map has no group any more.
void Quiz::applyGroups(const QJsonObject &groupMap) {
  if (groupMap.isEmpty())
    return;
  for (Player &player : players)
    player.group = 0;
  for (auto it = groupMap.begin(); it != groupMap.end(); ++it) {
    const int group = it.key().toInt();
    for (const QJsonValue &id : it.value().toArray()) {
      if (Player *player = playerById(id.toInt(-1)))
        player->group = group;
    }
  }
}

// A themed quiz drops the players who left from the results, and their seats with them.
void Quiz::dropMissingPlayers(const QJsonArray &results) {
  QSet<int> present;
  for (const QJsonValue &entry : results)
    present.insert(entry.toObject().value("gamePlayerId").toInt(-1));
  players.removeIf([&](const Player &player) { return !present.contains(player.id); });
}

void Quiz::addLatePlayers(const QJsonArray &newcomers) {
  for (const QJsonValue &entry : newcomers) {
    const Player player = playerOf(entry.toObject());
    if (player.id >= 0 && !playerById(player.id))
      players.append(player);
  }
}

Quiz::Media Quiz::mediaOf(const QJsonObject &songInfo, double startSeconds) const {
  Media result;
  result.songId = songInfo.value("videoInfo").toObject().value("id").toInt(-1);
  result.encrypted = songInfo.value("videoInfo").toObject().value("encrypted").toBool();
  result.playLength = songInfo.value("playLength").toDouble();
  result.startPercent = songInfo.value("startPoint").toDouble() / PercentToFraction;
  result.startSeconds = startSeconds;
  result.playbackSpeed = songInfo.contains("playbackSpeed") ? songInfo.value("playbackSpeed").toDouble(1.0) : 1.0;
  result.files = SongInfo::filesOf(songInfo.value("videoInfo").toObject().value("videoMap").toObject());
  return result;
}

void Quiz::setMedia(const QJsonObject &data) {
  const QJsonObject info = data.value("videoInfo").toObject();

  Media next;
  next.songId = info.value("id").toInt(-1);
  next.encrypted = info.value("encrypted").toBool();
  next.playLength = data.value("playLength").toDouble();
  next.startPercent = data.value("startPoint").toDouble() / PercentToFraction;
  next.startSeconds = data.value("startTime").toDouble();
  next.playbackSpeed = data.contains("playbackSpeed") ? data.value("playbackSpeed").toDouble(1.0) : 1.0;
  next.files = SongInfo::filesOf(info.value("videoMap").toObject());
  media = next;
}

void Quiz::startRound(const QJsonObject &data) {
  phase = Phase::Guessing;
  songNumber = data.value("songNumber").toInt();
  guessSeconds = data.value("time").toDouble() + data.value("extraGuessTime").toDouble();
  song = {};
  hint = {};
  hint.songValue = rules.songPoints;
  setChoices(data.value("multipleChoiceNames"));
  for (Player &player : players) {
    player.usedHints.clear();
    if (player.inGame)
      player.pose = CdnImage::Pose::Thinking;
    player.answered = false;
    player.answerShown = false;
    player.answer.clear();
    player.resultKnown = false;
    player.correct = false;
  }
}

void Quiz::markHintUsers(const QJsonObject &data) {
  const auto hintId = QuizRules::HintId(data.value("hintId").toInt());
  for (const QJsonValue &id : data.value("gamePlayerIds").toArray()) {
    if (Player *player = playerById(id.toInt(-1)))
      player->usedHints.insert(hintId);
  }
}

void Quiz::showEndPoses(const QJsonArray &resultStates) {
  for (const QJsonValue &entry : resultStates) {
    const QJsonObject result = entry.toObject();
    if (Player *player = playerById(result.value("gamePlayerId").toInt(-1)))
      player->pose = poseOf(result.value("pose"), player->pose);
  }
}

void Quiz::setChoices(const QJsonValue &names) {
  choices.clear();
  for (const QJsonValue &name : names.toArray()) {
    const QJsonObject json = name.toObject();
    choices.append({json.value("english").toString(), json.value("romaji").toString()});
  }
}

int Quiz::teamOf(const QString &name) const {
  for (const Player &player : players) {
    if (player.name == name)
      return player.team;
  }
  return 0;
}

// Teammates see each other's answers as they are typed.
void Quiz::shareTeamAnswer(const QJsonObject &data) {
  if (Player *player = playerById(data.value("gamePlayerId").toInt(-1))) {
    player->answer = data.value("answer").toString();
    player->answered = !player->answer.isEmpty();
    player->answerShown = true;
  }
}

void Quiz::markAnswered(const QJsonArray &groups) {
  for (const QJsonValue &group : groups) {
    for (const QJsonValue &id : group.toObject().value("gamePlayerIds").toArray()) {
      if (Player *player = playerById(id.toInt(-1))) {
        player->answered = true;
        player->pose = CdnImage::Pose::Waiting;
      }
    }
  }
}

void Quiz::showAnswers(const QJsonArray &answers) {
  phase = Phase::Answers;
  for (const QJsonValue &entry : answers) {
    const QJsonObject answer = entry.toObject();
    if (Player *player = playerById(answer.value("gamePlayerId").toInt(-1))) {
      player->answer = answer.value("answer").toString();
      player->answered = !player->answer.isEmpty();
      player->answerShown = true;
    }
  }
}

void Quiz::showResults(const QJsonObject &results) {
  phase = Phase::Reveal;
  addLatePlayers(results.value("lateJoinPlayers").toArray());
  if (isThemed())
    dropMissingPlayers(results.value("players").toArray());
  for (const QJsonValue &entry : results.value("players").toArray()) {
    const QJsonObject result = entry.toObject();
    Player *player = playerById(result.value("gamePlayerId").toInt(-1));
    if (!player)
      continue;
    player->score = result.value("score").toInt(player->score);
    player->correct = result.value("correct").toBool();
    // A player who gave no answer keeps standing as they were; the server picks wrong or confused for the others.
    if (player->correct)
      player->pose = CdnImage::Pose::Right;
    else if (!result.value("noAnswer").toBool())
      player->pose = poseOf(result.value("pose"), CdnImage::Pose::Wrong);
    player->listStatus = result.value("listStatus").toInt();
    player->resultKnown = true;
    player->answerShown = true;
    player->lastAnswer = player->answer;
    player->lastKnown = true;
    player->lastCorrect = player->correct;
  }
  applyGroups(results.value("groupMap").toObject());

  song = SongInfo::fromReveal(results.value("songInfo").toObject());
}
