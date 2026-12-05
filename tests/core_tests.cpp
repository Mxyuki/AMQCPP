#include <QFile>
#include <QJsonArray>
#include <QTemporaryDir>
#include <QTimeZone>
#include <QtTest>

#include "AccountVault.h"
#include "Aes256.h"
#include "AppRelease.h"
#include "CommandCatalog.h"
#include "CustomQuiz.h"
#include "AnswerSuggestions.h"
#include "Avatar.h"
#include "Friend.h"
#include "GameHistory.h"
#include "HostPresets.h"
#include "HostSettings.h"
#include "Lobby.h"
#include "PlayerProfile.h"
#include "Quiz.h"
#include "QuizSchedule.h"
#include "TeamPalette.h"
#include "Room.h"
#include "SecretBox.h"
#include "ServerText.h"
#include "UserSettings.h"

class CoreTests : public QObject {
  Q_OBJECT

private slots:
  void aesMatchesFipsVector();
  void secretBoxRoundTrips();
  void secretBoxRejectsWrongPassphrase();
  void secretBoxRejectsTampering();
  void vaultKeepsAccountsAcrossLaunches();
  void vaultConvertsPassphraseFile();
  void vaultFileHoldsNoPlainText();
  void vaultUpdatesExistingUsername();
  void vaultRemovesAccount();
  void catalogBuildsTypedPayload();
  void catalogReportsFieldErrors();
  void catalogSkipsEmptyOptionalFields();
  void roomReadsSettingsAndMode();
  void roomFollowsServerChanges();
  void roomIsRemovedByUnknownChange();
  void friendPresenceFollowsStatusAndGame();
  void friendIsLocatedByTheRoomTheyAreIn();
  void avatarBuildsHeadUrl();
  void profileReadsStatsAndBadges();
  void lobbyReadsPlayersAndRoles();
  void lobbyFollowsJoinsAndLeaves();
  void lobbyTracksReadinessAndHost();
  void lobbyEndsWhenClosedOrKicked();
  void quizReadsMediaFiles();
  void quizFollowsARound();
  void quizFinishesWithTheLobby();
  void suggestionsFoldSymbolsAndAccents();
  void suggestionsFindTitlesWithTheSymbolSkipped();
  void suggestionsRankPrefixesFirstAndKeepUpdates();
  void teamColorsStayDistinct();
  void lobbyClearsReadinessWhenSettingsChange();
  void lobbyTracksTeamsAndPings();
  void quizSharesTeamAnswersAndVotes();
  void scheduleTellsThemedFromRankedByChicagoDay();
  void roomReadsSongKindsDifficultyAndTeams();
  void friendInQuizOfTheDayCannotBeJoined();
  void quizResumesAGameThatIsAlreadyRunning();
  void quizLateJoinMakesTheSpectatorAPlayer();
  void lobbyReadsPlayersOfARunningGame();
  void hostSettingsStartFromAmqDefaults();
  void hostSettingsRejectWhatTheServerWouldRefuse();
  void hostSettingsBuildTheCompleteObject();
  void hostSettingsSendOnlyChanges();
  void hostSettingsOpenASoloRoomWithoutAName();
  void quizFollowsThePause();
  void serverTextTranslatesKeys();
  void userSettingsReadTheLogin();
  void gameHistoryKeepsTheNewestGames();
  void hostPresetsReplaceByNameAndDropPasswords();
  void appReleaseFindsThePlatformDownload();
  void appReleaseComparesVersionsNumerically();
  void customQuizReadsTheBrowserEntry();
  void customQuizRoomNeedsANameOnlyWithOthers();
  void lobbyFollowsTheCustomQuiz();
};

void CoreTests::aesMatchesFipsVector() {
  // FIPS-197 appendix C.3: encrypting the nonce block with a zero stream yields the raw block cipher output.
  const QByteArray key = QByteArray::fromHex("000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f");
  const QByteArray block = QByteArray::fromHex("00112233445566778899aabbccddeeff");
  const QByteArray output = Aes256(key).applyCounterMode(block, QByteArray(16, '\0'));
  QCOMPARE(output.toHex(), QByteArray("8ea2b7ca516745bfeafc49904b496089"));
}

void CoreTests::secretBoxRoundTrips() {
  const QByteArray message = "a message longer than one block, with unicode \xC3\xA9 inside";
  const auto opened = SecretBox::open(SecretBox::seal(message, "pass"), "pass");
  QVERIFY(opened.has_value());
  QCOMPARE(*opened, message);
}

void CoreTests::secretBoxRejectsWrongPassphrase() {
  QVERIFY(!SecretBox::open(SecretBox::seal("secret", "right"), "wrong").has_value());
}

void CoreTests::secretBoxRejectsTampering() {
  QByteArray sealed = SecretBox::seal("secret", "pass");
  sealed[sealed.size() / 2] = char(sealed[sealed.size() / 2] ^ 1);
  QVERIFY(!SecretBox::open(sealed, "pass").has_value());
  QVERIFY(!SecretBox::open("short", "pass").has_value());
}

void CoreTests::vaultKeepsAccountsAcrossLaunches() {
  QTemporaryDir directory;
  const QString path = directory.filePath("accounts.vault");
  AccountVault vault(path);
  QVERIFY(vault.open());
  QVERIFY(vault.save("first", "one"));
  QVERIFY(vault.save("second", "two"));

  AccountVault reopened(path);
  QVERIFY(reopened.open());
  QCOMPARE(reopened.accounts().size(), 2);
  QCOMPARE(reopened.accounts().at(1).username, QString("second"));
  QCOMPARE(reopened.accounts().at(1).password, QString("two"));
}

void CoreTests::vaultConvertsPassphraseFile() {
  QTemporaryDir directory;
  const QString path = directory.filePath("accounts.vault");
  QFile legacy(path);
  QVERIFY(legacy.open(QIODevice::WriteOnly));
  legacy.write(SecretBox::seal(R"({"accounts":[{"id":"1","username":"old","password":"pw"}]})", "pass"));
  legacy.close();

  AccountVault vault(path);
  QVERIFY(!vault.open());
  QVERIFY(!vault.unlock("nope"));
  QVERIFY(vault.unlock("pass"));

  AccountVault reopened(path);
  QVERIFY(reopened.open());
  QCOMPARE(reopened.accounts().size(), 1);
  QCOMPARE(reopened.accounts().first().username, QString("old"));
}

void CoreTests::vaultFileHoldsNoPlainText() {
  QTemporaryDir directory;
  const QString path = directory.filePath("accounts.vault");
  AccountVault vault(path);
  QVERIFY(vault.open());
  QVERIFY(vault.save("visible-username", "visible-password"));

  QFile file(path);
  QVERIFY(file.open(QIODevice::ReadOnly));
  const QByteArray content = file.readAll();
  QVERIFY(!content.contains("visible-username"));
  QVERIFY(!content.contains("visible-password"));
}

void CoreTests::vaultUpdatesExistingUsername() {
  QTemporaryDir directory;
  AccountVault vault(directory.filePath("accounts.vault"));
  QVERIFY(vault.open());
  QVERIFY(vault.save("same", "old"));
  QVERIFY(vault.save("same", "new"));
  QCOMPARE(vault.accounts().size(), 1);
  QCOMPARE(vault.accounts().first().password, QString("new"));
}

void CoreTests::vaultRemovesAccount() {
  QTemporaryDir directory;
  AccountVault vault(directory.filePath("accounts.vault"));
  QVERIFY(vault.open());
  QVERIFY(vault.save("gone", "x"));
  QVERIFY(vault.remove(vault.accounts().first().id));
  QVERIFY(vault.accounts().isEmpty());
  QVERIFY(!vault.remove("unknown"));
}

namespace {

CommandCatalog sampleCatalog() {
  return CommandCatalog::fromJson(R"({"commands": [{"type": "lobby", "command": "kick player", "fields": [
    {"name": "playerName", "kind": "text", "required": true},
    {"name": "count", "kind": "number", "required": true},
    {"name": "silent", "kind": "boolean", "required": false},
    {"name": "extra", "kind": "json", "required": false},
    {"name": "state", "kind": "auto", "required": false}]}]})");
}

}  // namespace

void CoreTests::catalogBuildsTypedPayload() {
  const CommandCatalog catalog = sampleCatalog();
  const auto *command = catalog.find("lobby", "kick player");
  QVERIFY(command);
  const auto payload = CommandCatalog::buildPayload(
      *command,
      {{"playerName", "ruruka"}, {"count", "3"}, {"silent", true}, {"extra", "[1,2]"}, {"state", "true"}});
  QVERIFY(payload.isValid());
  QCOMPARE(payload.data.value("playerName"), QJsonValue("ruruka"));
  QCOMPARE(payload.data.value("count"), QJsonValue(3));
  QCOMPARE(payload.data.value("silent"), QJsonValue(true));
  QCOMPARE(payload.data.value("extra").toArray().size(), 2);
  QCOMPARE(payload.data.value("state"), QJsonValue(true));
}

void CoreTests::catalogReportsFieldErrors() {
  const CommandCatalog catalog = sampleCatalog();
  const auto payload = CommandCatalog::buildPayload(*catalog.find("lobby", "kick player"),
                                                    {{"count", "three"}, {"extra", "{oops"}});
  QVERIFY(!payload.isValid());
  QVERIFY(payload.errors.contains("playerName"));
  QVERIFY(payload.errors.contains("count"));
  QVERIFY(payload.errors.contains("extra"));
}

void CoreTests::catalogSkipsEmptyOptionalFields() {
  const CommandCatalog catalog = sampleCatalog();
  const auto payload = CommandCatalog::buildPayload(*catalog.find("lobby", "kick player"),
                                                    {{"playerName", "ruruka"}, {"count", "1"}});
  QVERIFY(payload.isValid());
  QCOMPARE(payload.data.keys(), QStringList({"count", "playerName"}));
}

namespace {

QJsonObject sampleRoom() {
  return QJsonDocument::fromJson(R"({"id": 7, "host": "Hana", "inLobby": true, "numberOfPlayers": 2,
    "numberOfSpectators": 1, "friendNames": ["Aki"],
    "allPlayers": {"players": [{"name": "Hana", "level": 5}, {"name": "Aki", "level": 9}],
                   "spectators": [{"name": "Ren", "level": 1}]},
    "settings": {"roomName": "Late night", "roomSize": 8, "numberOfSongs": 20, "privateRoom": true,
                 "gameMode": "Multiplayer", "scoreType": 3, "showSelection": 1,
                 "guessTime": {"randomOn": false, "standardValue": 20}}})").object();
}

}  // namespace

void CoreTests::roomReadsSettingsAndMode() {
  const Room room = Room::fromJson(sampleRoom());
  QCOMPARE(room.name, QString("Late night"));
  QCOMPARE(room.capacity, 8);
  QCOMPARE(room.guessTime, QString("20"));
  QVERIFY(room.isPrivate);
  QCOMPARE(Room::modeId(room.mode), QString("speed"));
  QCOMPARE(room.players, QStringList({"Hana", "Aki"}));
  QVERIFY(room.canJoin());
}

void CoreTests::roomFollowsServerChanges() {
  Room room = Room::fromJson(sampleRoom());
  QCOMPARE(room.applyChange({{"changeType", "players"}, {"playerCount", 3}, {"playerName", "Mio"}, {"friend", "Mio"}}),
           Room::ChangeResult::Updated);
  QCOMPARE(room.playerCount, 3);
  QVERIFY(room.players.contains("Mio"));
  QVERIFY(room.friends.contains("Mio"));

  room.applyChange({{"changeType", "players"}, {"playerCount", 2}, {"playerName", "Mio"}, {"friend", "Mio"}});
  QVERIFY(!room.players.contains("Mio"));
  QVERIFY(!room.friends.contains("Mio"));

  room.applyChange({{"changeType", "game start"}});
  QVERIFY(!room.inLobby);
  QCOMPARE(room.songsLeft, 20);
  QVERIFY(!room.canJoin());

  room.applyChange({{"changeType", "settings"}, {"change", QJsonObject{{"roomSize", 2}, {"scoreType", 4}}}});
  QCOMPARE(room.capacity, 2);
  QCOMPARE(Room::modeId(room.mode), QString("lives"));
}

void CoreTests::roomIsRemovedByUnknownChange() {
  Room room = Room::fromJson(sampleRoom());
  QCOMPARE(room.applyChange({{"changeType", "closed"}}), Room::ChangeResult::Removed);
}

void CoreTests::friendPresenceFollowsStatusAndGame() {
  Friend entry = Friend::fromJson({{"name", "Aki"}, {"online", true}, {"status", 3}, {"gameState", QJsonValue::Null}});
  QCOMPARE(Friend::presenceId(entry.presence()), QString("away"));
  QVERIFY(!entry.canJoin());

  entry.setStatus(1, QJsonObject{{"gameId", 12}, {"inLobby", true}, {"private", true}});
  QCOMPARE(Friend::presenceId(entry.presence()), QString("lobby"));
  QVERIFY(entry.canJoin());
  QVERIFY(entry.game.isPrivate);

  entry.setStatus(1, QJsonObject{{"soloGame", true}});
  QVERIFY(!entry.canJoin());

  entry.setOnline(false);
  QCOMPARE(Friend::presenceId(entry.presence()), QString("offline"));
}

void CoreTests::friendIsLocatedByTheRoomTheyAreIn() {
  Friend entry = Friend::fromJson({{"name", "Aki"}, {"online", true}, {"status", 1}});
  QVERIFY(!entry.canJoin());

  const Room room = Room::fromJson(sampleRoom());
  QVERIFY(entry.setRoom(&room));
  QCOMPARE(entry.roomName, QString("Late night"));
  QVERIFY(entry.canJoin());
  QVERIFY(entry.roomIsPrivate);
  QVERIFY(!entry.setRoom(&room));

  QVERIFY(entry.setRoom(nullptr));
  QVERIFY(!entry.canJoin());
}

void CoreTests::avatarBuildsHeadUrl() {
  const Avatar active = Avatar::fromJson({{"avatarName", "Fuwagi"}, {"outfitName", "Traveling Merchant"},
                                          {"optionName", "Flower"}, {"colorName", "white"}, {"optionActive", 1}});
  QCOMPARE(active.headUrl().toString(QUrl::FullyEncoded),
           QString("https://animemusicquiz.com/cdn/v1/avatars/Fuwagi/Traveling%20Merchant/Flower/white/150px/Head.webp"));

  const Avatar inactive = Avatar::fromJson({{"avatarName", "Hibiki"}, {"outfitName", "Standard"},
                                            {"optionName", "Headphones"}, {"colorName", "red"}, {"optionActive", false}});
  QVERIFY(inactive.headUrl().toString(QUrl::FullyEncoded).contains("No%20Headphones"));
  QVERIFY(Avatar().headUrl().isEmpty());
}

void CoreTests::profileReadsStatsAndBadges() {
  const auto profile = PlayerProfile::fromJson(QJsonDocument::fromJson(R"({"name": "Aki", "level": 12,
    "creationDate": {"value": "06/10/2019", "hidden": false}, "songCount": {"value": 158935, "hidden": true},
    "guessPercent": {"value": "75.17", "hidden": false}, "list": {"listUser": "Aki"},
    "badges": [{"fileName": "b.webp", "slot": 2}, {"fileName": "a.webp", "slot": 1}]})").object());
  QCOMPARE(profile.level, 12);
  QCOMPARE(profile.songCount.value, QString("158935"));
  QVERIFY(profile.songCount.hidden);
  QCOMPARE(profile.badges.first().fileName, QString("a.webp"));
  QCOMPARE(profile.toVariantMap().value("badges").toList().size(), 2);
}

namespace {

QJsonObject sampleLobby() {
  return QJsonDocument::fromJson(R"({"gameId": 9, "hostName": "Hana", "soloMode": false,
    "settings": {"roomName": "Late night", "roomSize": 8},
    "players": [{"gamePlayerId": 1, "name": "Hana", "level": 40, "ready": false,
                 "avatar": {"avatar": {"avatarName": "Hibiki", "outfitName": "Standard", "optionName": "Headphones",
                                       "colorName": "red", "optionActive": true}}},
                {"gamePlayerId": 2, "name": "Aki", "level": 12, "ready": true}],
    "spectators": [{"name": "Ren", "level": 3}]})").object();
}

}  // namespace

void CoreTests::lobbyReadsPlayersAndRoles() {
  const Lobby lobby = Lobby::fromJson(sampleLobby(), "Aki");
  QCOMPARE(lobby.roomName, QString("Late night"));
  QCOMPARE(lobby.capacity, 8);
  QCOMPARE(lobby.players.size(), 2);
  QCOMPARE(lobby.readyCount(), 1);
  QVERIFY(lobby.isReady());
  QVERIFY(!lobby.isHost());
  QVERIFY(!lobby.isSpectator());
  QVERIFY(lobby.players.first().avatar.isValid());
  QVERIFY(Lobby::fromJson(sampleLobby(), "Ren").isSpectator());
  QVERIFY(Lobby::fromJson(sampleLobby(), "Hana").isHost());
}

void CoreTests::lobbyFollowsJoinsAndLeaves() {
  Lobby lobby = Lobby::fromJson(sampleLobby(), "Aki");
  auto result = lobby.apply("New Player", {{"gamePlayerId", 3}, {"name", "Mio"}, {"level", 5}});
  QCOMPARE(result.outcome, Lobby::Outcome::Updated);
  QCOMPARE(lobby.players.size(), 3);
  QCOMPARE(result.events.first().kind, Lobby::Event::Kind::Joined);

  lobby.apply("Player Left", {{"player", QJsonObject{{"gamePlayerId", 3}, {"name", "Mio"}}}, {"newHost", "Aki"}});
  QCOMPARE(lobby.players.size(), 2);
  QVERIFY(lobby.isHost());

  lobby.apply("Spectator Change To Player", {{"gamePlayerId", 4}, {"name", "Ren"}});
  QVERIFY(lobby.spectators.isEmpty());
  QVERIFY(lobby.findPlayer("Ren"));

  lobby.apply("Player Changed To Spectator", {{"playerDescription", QJsonObject{{"gamePlayerId", 4}, {"name", "Ren"}}},
                                              {"spectatorDescription", QJsonObject{{"name", "Ren"}}}});
  QVERIFY(!lobby.findPlayer("Ren"));
  QVERIFY(lobby.findSpectator("Ren"));
}

void CoreTests::lobbyTracksReadinessAndHost() {
  Lobby lobby = Lobby::fromJson(sampleLobby(), "Aki");
  lobby.apply("Player Ready Change", {{"gamePlayerId", 1}, {"ready", true}});
  QCOMPARE(lobby.readyCount(), 2);
  lobby.apply("Player Ready Change", {{"gamePlayerId", 2}, {"ready", false}});
  QVERIFY(!lobby.isReady());
  lobby.apply("Host Promotion", {{"newHost", "Aki"}});
  QVERIFY(lobby.isHost());
  lobby.apply("Room Settings Changed", {{"changes", QJsonObject{{"roomName", "Renamed"}, {"roomSize", 4}}}});
  QCOMPARE(lobby.roomName, QString("Renamed"));
  QCOMPARE(lobby.capacity, 4);
  QCOMPARE(lobby.apply("Game Starting", {}).outcome, Lobby::Outcome::Started);
  QVERIFY(lobby.started);
}

void CoreTests::lobbyEndsWhenClosedOrKicked() {
  Lobby lobby = Lobby::fromJson(sampleLobby(), "Aki");
  QCOMPARE(lobby.apply("game closed", {{"reason", "host left"}}).outcome, Lobby::Outcome::Ended);
  QCOMPARE(lobby.apply("Kicked From Game", {}).endReason, QString("kicked"));
  QCOMPARE(lobby.apply("something unrelated", {}).outcome, Lobby::Outcome::Ignored);
}

namespace {

Quiz sampleQuiz() {
  return Quiz::fromJson(QJsonDocument::fromJson(R"({"players": [
    {"gamePlayerId": 1, "name": "Hana", "level": 40, "score": 0, "avatarInfo": {"avatar": {"avatarName": "Hibiki"}}},
    {"gamePlayerId": 2, "name": "Aki", "level": 12, "score": 0}]})").object(), "Aki");
}

}  // namespace

void CoreTests::quizReadsMediaFiles() {
  Quiz quiz = sampleQuiz();
  QCOMPARE(quiz.players.size(), 2);
  const auto result = quiz.apply("quiz next video info", QJsonDocument::fromJson(R"({"videoInfo": {"id": 77,
    "encrypted": false, "videoMap": {"catbox": {"0": "a.mp3", "480": "b.webm", "720": "c.webm"}}},
    "playLength": 20, "startPoint": 50, "playbackSpeed": 1})").object());
  QCOMPARE(result.outcome, Quiz::Outcome::MediaReady);
  QCOMPARE(quiz.media.songId, 77);
  QCOMPARE(quiz.media.files.value(480), QString("b.webm"));
  QCOMPARE(quiz.media.files.size(), 3);
  QCOMPARE(quiz.media.startPercent, 0.5);
}

void CoreTests::quizFollowsARound() {
  Quiz quiz = sampleQuiz();
  quiz.apply("quiz ready", QJsonObject{{"numberOfSongs", 10}});
  QCOMPARE(quiz.songTotal, 10);
  QCOMPARE(quiz.apply("play next song", QJsonObject{{"songNumber", 1}, {"time", 20}, {"extraGuessTime", 0}}).outcome,
           Quiz::Outcome::SongStarted);
  QCOMPARE(quiz.phase, Quiz::Phase::Guessing);
  QCOMPARE(quiz.guessSeconds, 20.0);

  quiz.apply("player answered", QJsonArray{QJsonObject{{"gamePlayerIds", QJsonArray{1}}, {"answerTime", 3}}});
  QVERIFY(quiz.players.at(0).answered);
  QVERIFY(!quiz.players.at(1).answered);

  quiz.apply("guess phase over", {});
  QCOMPARE(quiz.phase, Quiz::Phase::Answers);
  quiz.apply("player answers", QJsonObject{{"answers", QJsonArray{QJsonObject{{"gamePlayerId", 1}, {"answer", "Naruto"}},
                                                                   QJsonObject{{"gamePlayerId", 2}, {"answer", ""}}}}});
  QCOMPARE(quiz.players.at(0).answer, QString("Naruto"));
  QVERIFY(quiz.players.at(0).answerShown);

  quiz.apply("answer results", QJsonDocument::fromJson(R"({"players": [
    {"gamePlayerId": 1, "correct": true, "score": 1}, {"gamePlayerId": 2, "correct": false, "score": 0}],
    "songInfo": {"animeNames": {"english": "Naruto", "romaji": "Naruto"}, "songName": "Blue Bird",
                 "artist": "Ikimono", "type": 1, "typeNumber": 3}})").object());
  QCOMPARE(quiz.phase, Quiz::Phase::Reveal);
  QVERIFY(quiz.players.at(0).correct);
  QCOMPARE(quiz.players.at(0).score, 1);
  QCOMPARE(quiz.song.name, QString("Blue Bird"));
  QCOMPARE(quiz.song.number, 3);

  quiz.apply("play next song", QJsonObject{{"songNumber", 2}, {"time", 20}});
  QVERIFY(quiz.players.at(0).answer.isEmpty());
  QVERIFY(!quiz.players.at(0).resultKnown);
  QCOMPARE(quiz.players.at(0).score, 1);
}

void CoreTests::quizFinishesWithTheLobby() {
  Quiz quiz = sampleQuiz();
  const auto result = quiz.apply("quiz over", QJsonObject{{"gameId", 9}});
  QCOMPARE(result.outcome, Quiz::Outcome::Finished);
  QCOMPARE(result.lobbyInfo.value("gameId").toInt(), 9);
  QCOMPARE(quiz.apply("nothing relevant", {}).outcome, Quiz::Outcome::Ignored);
}

void CoreTests::suggestionsFoldSymbolsAndAccents() {
  QCOMPARE(AnswerSuggestions::normalize(QString::fromUtf8("Spy \xC3\x97 Family")), QString("spy x family"));
  QCOMPARE(AnswerSuggestions::normalize(QString::fromUtf8("K-On!! \xE2\x98\x85 Caf\xC3\xA9")), QString("k on cafe"));
  QCOMPARE(AnswerSuggestions::normalize(QString::fromUtf8("Shinkai\xC4\x8D\xC5\x8D \xC2\xB2")), QString("shinkaico 2"));
  QCOMPARE(AnswerSuggestions::normalize("Don't Stop"), QString("dont stop"));
}

void CoreTests::suggestionsFindTitlesWithTheSymbolSkipped() {
  AnswerSuggestions names;
  names.setNames({QString::fromUtf8("Spy \xC3\x97 Family"), "Spy Kids", "Attack on Titan", "Another"}, 1);
  QVERIFY(names.suggest("spy x family", 5).contains(QString::fromUtf8("Spy \xC3\x97 Family")));
  QVERIFY(names.suggest("spy family", 5).contains(QString::fromUtf8("Spy \xC3\x97 Family")));
  QVERIFY(!names.suggest("spy family", 5).contains("Spy Kids"));
  QVERIFY(names.suggest("titan", 5).contains("Attack on Titan"));
  QVERIFY(names.suggest("zzz", 5).isEmpty());
  QVERIFY(names.suggest("   ", 5).isEmpty());
}

void CoreTests::suggestionsRankPrefixesFirstAndKeepUpdates() {
  AnswerSuggestions names;
  names.setNames({"The Naruto Story", "Naruto", "Boruto Naruto Next"}, 4);
  QCOMPARE(names.suggest("naruto", 3).first(), QString("Naruto"));
  names.applyUpdate({"Naruto"}, {"Naruto Shippuden"}, 5);
  QCOMPARE(names.version(), 5);
  QCOMPARE(names.suggest("naruto", 3).first(), QString("Naruto Shippuden"));
  const auto restored = AnswerSuggestions::fromJson(names.toJson());
  QCOMPARE(restored.size(), names.size());
  QCOMPARE(restored.version(), 5);
}

void CoreTests::teamColorsStayDistinct() {
  const TeamPalette palette(0.2);
  QSet<QString> seen;
  for (int team = 1; team <= 40; ++team) {
    const QString color = palette.colorFor(team);
    QVERIFY(color.startsWith('#') && color.size() == 7);
    seen.insert(color);
  }
  QCOMPARE(seen.size(), 40);
  QVERIFY(palette.colorFor(0).isEmpty());
}

void CoreTests::lobbyClearsReadinessWhenSettingsChange() {
  Lobby lobby = Lobby::fromJson(sampleLobby(), "Aki");
  QVERIFY(lobby.isReady());
  lobby.apply("Room Settings Changed", {{"changes", QJsonObject{{"roomSize", 6}}}});
  QVERIFY(!lobby.isReady());
  QCOMPARE(lobby.readyCount(), 0);
  QCOMPARE(lobby.waitingCount(), 1);
}

void CoreTests::lobbyTracksTeamsAndPings() {
  Lobby lobby = Lobby::fromJson(sampleLobby(), "Aki");
  lobby.apply("Room Settings Changed", {{"changes", QJsonObject{{"numberOfTeams", 4}}}});
  QCOMPARE(lobby.teamCount, 4);
  lobby.apply("join team", {{"gamePlayerId", 2}, {"newTeam", 3}});
  QCOMPARE(lobby.selfTeam(), 3);
  lobby.apply("join team", {{"gamePlayerId", 2}, {"newTeam", QJsonValue::Null}});
  QCOMPARE(lobby.selfTeam(), 0);
  QCOMPARE(lobby.apply("ready ping", {}).outcome, Lobby::Outcome::Pinged);
}

void CoreTests::quizSharesTeamAnswersAndVotes() {
  Quiz quiz = Quiz::fromJson(QJsonDocument::fromJson(R"({"players": [
    {"gamePlayerId": 1, "name": "Hana", "teamNumber": 2}, {"gamePlayerId": 2, "name": "Aki", "teamNumber": 2},
    {"gamePlayerId": 3, "name": "Ren", "teamNumber": 5}]})").object(), "Aki");
  QCOMPARE(quiz.teamOf("Aki"), 2);
  quiz.apply("play next song", QJsonObject{{"songNumber", 1}, {"time", 20}});
  quiz.apply("team member answer", QJsonObject{{"gamePlayerId", 1}, {"answer", "Bleach"}});
  QCOMPARE(quiz.players.at(0).answer, QString("Bleach"));
  QVERIFY(quiz.players.at(0).answerShown);
  QVERIFY(!quiz.players.at(2).answerShown);

  quiz.apply("return lobby vote start", QJsonObject{{"voteDuration", 15}});
  QVERIFY(quiz.returnVoteActive);
  QCOMPARE(quiz.returnVoteSeconds, 15.0);
  quiz.apply("return lobby vote result", QJsonObject{{"passed", true}});
  QVERIFY(!quiz.returnVoteActive);
}

void CoreTests::scheduleTellsThemedFromRankedByChicagoDay() {
  // Saturday 14 November 2026, noon in Chicago.
  const QDateTime saturday(QDate(2026, 11, 14), QTime(18, 0), QTimeZone::utc());
  const QJsonObject request = QuizSchedule::requestFor(saturday);
  QCOMPARE(request.value("year").toInt(), 2026);
  QCOMPARE(request.value("week").toInt(), 46);

  QuizSchedule schedule;
  QCOMPARE(schedule.kindAt(saturday), QuizSchedule::Kind::Unknown);
  schedule.apply({{"year", 2026}, {"week", 46}, {"themedQuizzes", QJsonArray{QJsonObject{{"day", 6}, {"name", "x"}}}}});
  QCOMPARE(schedule.kindAt(saturday), QuizSchedule::Kind::Themed);
  QCOMPARE(schedule.kindAt(saturday.addDays(-1)), QuizSchedule::Kind::Ranked);
  QCOMPARE(schedule.kindAt(saturday.addDays(7)), QuizSchedule::Kind::Unknown);
  // Just after midnight in Chicago is still the previous day for a player in Europe.
  const QDateTime lateFriday(QDate(2026, 11, 14), QTime(4, 0), QTimeZone::utc());
  QCOMPARE(schedule.kindAt(lateFriday), QuizSchedule::Kind::Ranked);
}

void CoreTests::roomReadsSongKindsDifficultyAndTeams() {
  QJsonObject json = sampleRoom();
  QJsonObject settings = json.value("settings").toObject();
  settings.insert("teamSize", 3);
  settings.insert("songType", QJsonObject{{"standardValue", QJsonObject{{"openings", true}, {"endings", true}, {"inserts", false}}},
                                          {"advancedValue", QJsonObject{{"openings", 5}, {"endings", 0}, {"inserts", 0}, {"random", 15}}}});
  settings.insert("songDifficulity", QJsonObject{{"advancedOn", true}, {"advancedValue", QJsonArray{10, 20}}});
  json.insert("settings", settings);

  Room room = Room::fromJson(json);
  QCOMPARE(room.teamSize, 3);
  QVERIFY(room.songKinds().openings);
  QVERIFY(room.songKinds().endings);
  QVERIFY(!room.songKinds().inserts);
  QVERIFY(room.difficulty().isRange);
  QCOMPARE(room.difficulty().low, 10);
  QCOMPARE(room.difficulty().high, 20);

  room.applyChange({{"changeType", "settings"}, {"change", QJsonObject{{"songDifficulity", QJsonObject{{"advancedOn", false},
      {"standardValue", QJsonObject{{"easy", true}, {"medium", true}, {"beginner", false}, {"hard", false}, {"expert", false}}}}}}}});
  QVERIFY(!room.difficulty().isRange);
  QCOMPARE(room.difficulty().levels, QStringList({"easy", "medium"}));
  QCOMPARE(room.settings.value("roomName").toString(), QString("Late night"));
}

void CoreTests::friendInQuizOfTheDayCannotBeJoined() {
  Friend entry = Friend::fromJson({{"name", "Aki"}, {"online", true}, {"status", 1},
                                   {"gameState", QJsonObject{{"gameId", 4}, {"inLobby", true}, {"isQuizOfTheDay", true}}}});
  QVERIFY(entry.game.isQuizOfTheDay);
  QVERIFY(!entry.canJoin());
}

namespace {

QJsonObject runningGame(int state) {
  return QJsonDocument::fromJson(QByteArray(R"({"gameId": 9, "hostName": "Hana", "inLobby": false,
    "settings": {"roomName": "Mid", "roomSize": 8, "modifiers": {"quizJoin": true}},
    "spectators": [{"name": "Aki"}],
    "quizState": {"state": )") + QByteArray::number(state) + R"(, "songNumber": 5, "totalSongNumbers": 20,
      "guessTime": 20, "extraGuessTime": 0, "songTimer": 6,
      "players": [{"gamePlayerId": 1, "name": "Hana", "level": 40, "score": 3, "inGame": true,
                   "avatarInfo": {"avatar": {"avatarName": "Hibiki"}}, "answer": "Naruto", "correct": true},
                  {"gamePlayerId": 2, "name": "Ren", "level": 5, "score": 1, "inGame": true}],
      "songInfo": {"videoInfo": {"id": 7, "videoMap": {"catbox": {"480": "a.webm"}}}, "playLength": 20, "startPoint": 25,
                   "animeNames": {"english": "Naruto", "romaji": "Naruto"}, "songName": "Blue Bird", "artist": "x",
                   "type": 1, "typeNumber": 3},
      "nextVideoInfo": {"videoInfo": {"id": 8, "videoMap": {"catbox": {"480": "b.webm"}}}, "playLength": 20, "startPoint": 50}}})")
      .object();
}

}  // namespace

void CoreTests::quizResumesAGameThatIsAlreadyRunning() {
  const Quiz guessing = Quiz::fromRunning(runningGame(3), "Aki");
  QCOMPARE(guessing.players.size(), 2);
  QCOMPARE(guessing.phase, Quiz::Phase::Guessing);
  QCOMPARE(guessing.songNumber, 5);
  QCOMPARE(guessing.songTotal, 20);
  QCOMPARE(guessing.elapsedSeconds, 6.0);
  QCOMPARE(guessing.media.songId, 7);
  QCOMPARE(guessing.media.startSeconds, 6.0);
  QVERIFY(guessing.upcoming.has_value());
  QCOMPARE(guessing.upcoming->songId, 8);
  QVERIFY(guessing.quizJoin);
  QVERIFY(guessing.players.at(0).avatar.isValid());

  const Quiz reveal = Quiz::fromRunning(runningGame(5), "Aki");
  QCOMPARE(reveal.phase, Quiz::Phase::Reveal);
  QCOMPARE(reveal.media.startSeconds, 0.0);
  QCOMPARE(reveal.song.name, QString("Blue Bird"));
  QVERIFY(reveal.players.at(0).answerShown);
  QVERIFY(reveal.players.at(0).correct);
  QVERIFY(!reveal.players.at(1).answerShown);
}

void CoreTests::quizLateJoinMakesTheSpectatorAPlayer() {
  Quiz quiz = Quiz::fromRunning(runningGame(3), "Aki");
  QVERIFY(quiz.apply("late join triggered", {}).outcome == Quiz::Outcome::Updated);
  QVERIFY(quiz.joiningGame);
  const auto other = quiz.apply("player late join", QJsonObject{{"newPlayer", QJsonObject{{"gamePlayerId", 3}, {"name", "Sora"}}}});
  QCOMPARE(other.outcome, Quiz::Outcome::Updated);
  QCOMPARE(quiz.players.size(), 3);
  const auto self = quiz.apply("player late join", QJsonObject{{"newPlayer", QJsonObject{{"gamePlayerId", 4}, {"name", "Aki"}}}});
  QCOMPARE(self.outcome, Quiz::Outcome::JoinedGame);
  QVERIFY(!quiz.joiningGame);
  QCOMPARE(quiz.players.size(), 4);
}

void CoreTests::lobbyReadsPlayersOfARunningGame() {
  const Lobby lobby = Lobby::fromJson(runningGame(3), "Aki");
  QVERIFY(lobby.started);
  QCOMPARE(lobby.players.size(), 2);
  QVERIFY(lobby.quizJoin);
  QVERIFY(lobby.isSpectator());
  QVERIFY(lobby.players.first().avatar.isValid());
}

void CoreTests::hostSettingsStartFromAmqDefaults() {
  const HostSettings settings = HostSettings::defaults();
  QCOMPARE(settings.roomSize, 8);
  QCOMPARE(settings.numberOfSongs, 20);
  QCOMPARE(settings.guessSeconds, 20);
  QVERIFY(settings.openings && settings.endings && !settings.inserts);
  QCOMPARE(settings.difficulty.size(), 5);
  QVERIFY(settings.quizJoin);
  QVERIFY(!settings.dubSongs);
}

void CoreTests::hostSettingsRejectWhatTheServerWouldRefuse() {
  HostSettings settings = HostSettings::defaults();
  QVERIFY(settings.validate().contains("roomName"));
  settings.roomName = "A quiet room";
  QVERIFY(settings.validate().isEmpty());
  settings.roomName = "This name is far too long to be accepted";
  QVERIFY(settings.validate().contains("roomName"));
  settings.roomName = "Secret";
  settings.isPrivate = true;
  QVERIFY(settings.validate().contains("password"));
  settings.password = "pw";
  settings.openings = settings.endings = settings.inserts = false;
  QVERIFY(settings.validate().contains("songTypes"));
  settings.openings = true;
  settings.difficulty.clear();
  QVERIFY(settings.validate().contains("difficulty"));
}

void CoreTests::hostSettingsBuildTheCompleteObject() {
  const HostSettings base = HostSettings::defaults();
  const HostSettings settings = HostSettings::fromVariant(
      {{"roomName", "Night"}, {"roomSize", 12}, {"numberOfSongs", 30}, {"guessSeconds", 15}, {"inserts", true},
       {"songSelection", 1}, {"difficulty", QStringList{"easy", "medium"}}, {"scoreType", 4}, {"dubSongs", true}},
      base);
  const QJsonObject json = settings.toJson();
  QCOMPARE(json.value("roomName").toString(), QString("Night"));
  QCOMPARE(json.value("roomSize").toInt(), 12);
  QCOMPARE(json.value("numberOfSongs").toInt(), 30);
  QCOMPARE(json.value("guessTime").toObject().value("standardValue").toInt(), 15);
  QCOMPARE(json.value("songType").toObject().value("advancedValue").toObject().value("random").toInt(), 30);
  QVERIFY(json.value("songType").toObject().value("standardValue").toObject().value("inserts").toBool());
  QCOMPARE(json.value("songSelection").toObject().value("advancedValue").toObject().value("random").toInt(), 30);
  QVERIFY(json.value("songDifficulity").toObject().value("standardValue").toObject().value("easy").toBool());
  QVERIFY(!json.value("songDifficulity").toObject().value("standardValue").toObject().value("hard").toBool());
  QCOMPARE(json.value("scoreType").toInt(), 4);
  QVERIFY(json.value("modifiers").toObject().value("dubSongs").toBool());
  QVERIFY(json.contains("hintSetup"));
  QVERIFY(json.contains("vintage"));
  QCOMPARE(json.value("gameMode").toString(), QString("Multiplayer"));

  const QJsonObject solo = HostSettings::fromVariant({{"solo", true}, {"isPrivate", true}}, base).toJson();
  QCOMPARE(solo.value("roomSize").toInt(), 8);
  QCOMPARE(solo.value("gameMode").toString(), QString("Solo"));
  QVERIFY(!solo.value("privateRoom").toBool());
}

void CoreTests::hostSettingsSendOnlyChanges() {
  const HostSettings base = HostSettings::fromVariant({{"roomName", "Night"}}, HostSettings::defaults());
  const QJsonObject current = base.toJson();
  QVERIFY(HostSettings::fromJson(current).changesFrom(current).isEmpty());

  const HostSettings edited = HostSettings::fromVariant({{"roomSize", 16}, {"guessSeconds", 30}}, HostSettings::fromJson(current));
  const QJsonObject changes = edited.changesFrom(current);
  QCOMPARE(changes.value("roomSize").toInt(), 16);
  QVERIFY(changes.contains("guessTime"));
  QVERIFY(!changes.contains("roomName"));
  QVERIFY(!changes.contains("password"));
}

void CoreTests::hostSettingsOpenASoloRoomWithoutAName() {
  const HostSettings solo =
      HostSettings::fromVariant({{"solo", true}, {"roomName", ""}, {"teamSize", 3}}, HostSettings::defaults());
  QVERIFY(solo.validate().isEmpty());
  QCOMPARE(solo.toJson().value("roomName").toString(), QString("Solo"));
  QCOMPARE(solo.toJson().value("teamSize").toInt(), 1);

  const HostSettings unnamed = HostSettings::fromVariant({{"roomName", ""}}, HostSettings::defaults());
  QVERIFY(unnamed.validate().contains("roomName"));
}

void CoreTests::quizFollowsThePause() {
  Quiz quiz = sampleQuiz();
  QCOMPARE(quiz.apply("quiz pause triggered", QJsonObject{}).outcome, Quiz::Outcome::Updated);
  QVERIFY(quiz.paused);

  const auto resumed = quiz.apply("quiz unpause triggered", QJsonObject{{"doCountDown", true}, {"countDownLength", 3000}});
  QCOMPARE(resumed.outcome, Quiz::Outcome::Resuming);
  QVERIFY(!quiz.paused);
  QCOMPARE(quiz.resumeSeconds, 3.0);

  quiz.apply("quiz pause triggered", QJsonObject{});
  quiz.apply("return lobby vote result", QJsonObject{{"passed", true}});
  QVERIFY(!quiz.paused);

  const Quiz joined = Quiz::fromRunning(
      QJsonObject{{"quizState", QJsonObject{{"state", 10}, {"inPauseEndTransition", false}}}}, "Aki");
  QVERIFY(joined.paused);
}

void CoreTests::serverTextTranslatesKeys() {
  const ServerText text = ServerText::fromJson(R"({"game_settings": {"alerts": {
    "room_name_missing": "Room name missing", "kicked": "_NAME_ kicked you _BOLD_now_BOLD_"}}})");
  QCOMPARE(text.translate("game_settings.alerts.room_name_missing"), QString("Room name missing"));
  QCOMPARE(text.translate("game_settings.alerts.kicked", {{"name", "Aki"}}), QString("Aki kicked you now"));
  QCOMPARE(text.translate("Already plain text"), QString("Already plain text"));
}

void CoreTests::userSettingsReadTheLogin() {
  const auto login = QJsonDocument::fromJson(R"({"malName": "aki", "malLastUpdate": "2026-11-02T10:00:00.000Z",
    "aniList": "", "kitsu": null, "animeOshi": "oshi",
    "settings": {"voteSkipGuess": true, "voteSkipReplay": false, "useWatched": true, "useCompleted": true,
                 "useOnHold": false, "useDropped": false, "usePlanning": true}})").object();
  const UserSettings settings = UserSettings::fromLogin(login);
  QVERIFY(settings.autoSkipGuess);
  QVERIFY(!settings.autoSkipReplay);
  QCOMPARE(settings.lists[0].username, QString("aki"));
  QCOMPARE(settings.lists[0].lastUpdate, QString("2026-11-02"));
  QVERIFY(settings.lists[2].username.isEmpty());
  QCOMPARE(settings.lists[3].username, QString("oshi"));
  QVERIFY(settings.statuses[0] && settings.statuses[1] && !settings.statuses[2] && settings.statuses[4]);

  QCOMPARE(UserSettings::listType(UserSettings::Site::AnimeOshi), QString("ANIME_OSHI"));
  QCOMPARE(UserSettings::statusCommand(UserSettings::Status::OnHold), QString("update use list entry on hold"));
  QCOMPARE(UserSettings::siteOfDateEvent("aniListLastUpdate update"), 1);
  QCOMPARE(UserSettings::siteOfDateEvent("something else"), -1);
}

void CoreTests::gameHistoryKeepsTheNewestGames() {
  GameHistory history;
  for (int index = 0; index < GameHistory::MaxGames + 2; ++index) {
    GameHistory::Song song{"Anime", "Anime", "Song", "Artist", 1, 1, "Anime", index % 2 == 0};
    history.add({QDateTime(QDate(2026, 1, 1), QTime(12, index % 60), QTimeZone::UTC),
                 QStringLiteral("Room %1").arg(index), {song, song}});
  }
  QCOMPARE(history.games().size(), GameHistory::MaxGames);
  QCOMPARE(history.games().first().roomName, QStringLiteral("Room %1").arg(GameHistory::MaxGames + 1));

  const GameHistory reloaded = GameHistory::fromJson(history.toJson());
  QCOMPARE(reloaded.games().size(), GameHistory::MaxGames);
  const GameHistory::Game &newest = reloaded.games().first();
  QCOMPARE(newest.played, history.games().first().played);
  QCOMPARE(newest.songs.size(), 2);
  QCOMPARE(newest.correctCount(), 0);
  QCOMPARE(newest.songs.first().answer, QStringLiteral("Anime"));
}

void CoreTests::hostPresetsReplaceByNameAndDropPasswords() {
  HostPresets presets;
  presets.save("Easy", {{"roomSize", 8}, {"password", "secret"}});
  presets.save("Hard", {{"roomSize", 4}});
  presets.save("Easy", {{"roomSize", 12}});
  presets.setLast({{"roomSize", 6}, {"password", "secret"}});
  QCOMPARE(presets.names(), QStringList({"Easy", "Hard"}));

  const HostPresets reloaded = HostPresets::fromJson(presets.toJson());
  QCOMPARE(reloaded.find("Easy")->value("roomSize").toInt(), 12);
  QVERIFY(!reloaded.last()->contains("password"));
  QCOMPARE(reloaded.last()->value("roomSize").toInt(), 6);

  presets.remove("Hard");
  QCOMPARE(presets.names(), QStringList({"Easy"}));
  QVERIFY(!presets.find("Hard"));
}

void CoreTests::appReleaseFindsThePlatformDownload() {
  const QByteArray json = R"({"tag_name": "v0.2.0", "html_url": "https://example.com/notes", "draft": false,
    "prerelease": false, "assets": [
      {"name": "AMQClient-0.2.0-android.apk", "browser_download_url": "https://example.com/app.apk"},
      {"name": "AMQClient-0.2.0-windows-setup.exe", "browser_download_url": "https://example.com/setup.exe"}]})";
  const auto windows = AppRelease::fromGitHub(json, AppRelease::Platform::Windows);
  QVERIFY(windows);
  QCOMPARE(windows->version, QStringLiteral("0.2.0"));
  QCOMPARE(windows->notesUrl, QUrl("https://example.com/notes"));
  QCOMPARE(windows->downloadUrl, QUrl("https://example.com/setup.exe"));
  QCOMPARE(AppRelease::fromGitHub(json, AppRelease::Platform::Android)->downloadUrl, QUrl("https://example.com/app.apk"));
  QVERIFY(!AppRelease::fromGitHub(R"({"tag_name": "v0.3.0", "draft": true})", AppRelease::Platform::Windows));
}

void CoreTests::appReleaseComparesVersionsNumerically() {
  QVERIFY(AppRelease::isNewer("0.10.0", "0.9.3"));
  QVERIFY(AppRelease::isNewer("v0.1.1", "0.1.0"));
  QVERIFY(AppRelease::isNewer("0.1.0.1", "0.1.0"));
  QVERIFY(!AppRelease::isNewer("0.1.0", "0.1.0"));
  QVERIFY(!AppRelease::isNewer("0.0.9", "0.1.0"));
}

void CoreTests::customQuizReadsTheBrowserEntry() {
  const CustomQuiz quiz = CustomQuiz::fromJson(QJsonDocument::fromJson(R"({"customQuizId": 42, "name": "Mecha",
    "creatorName": "Ren", "songCount": 30, "likes": 7, "difficulty": 61, "opIncluded": 1,
    "edIncluded": 0, "inIncluded": 1})").object());
  QCOMPARE(quiz.id, 42);
  QCOMPARE(quiz.name, QStringLiteral("Mecha"));
  QCOMPARE(quiz.creator, QStringLiteral("Ren"));
  QCOMPARE(quiz.songCount, 30);
  QVERIFY(quiz.openings && !quiz.endings && quiz.inserts);
  QCOMPARE(quiz.difficultyLevel(), CustomQuiz::Difficulty::Easy);
  QCOMPARE(CustomQuiz{.difficulty = 60}.difficultyLevel(), CustomQuiz::Difficulty::Medium);
  QCOMPARE(CustomQuiz{.difficulty = 24}.difficultyLevel(), CustomQuiz::Difficulty::Hard);
}

void CoreTests::customQuizRoomNeedsANameOnlyWithOthers() {
  CustomQuizRoom room = CustomQuizRoom::fromVariant({{"quizId", 42}, {"solo", true}, {"roomName", "ignored"}});
  QVERIFY(room.validate().isEmpty());
  const QJsonObject solo = room.toJson();
  QCOMPARE(solo.value("quizId").toInt(), 42);
  QVERIFY(solo.value("soloRoom").toBool());
  QVERIFY(solo.value("roomName").toString().isEmpty());

  room = CustomQuizRoom::fromVariant({{"quizId", 42}, {"solo", false}, {"roomName", "  "}, {"scoreType", 3}});
  QVERIFY(room.validate().contains("roomName"));
  room.roomName = QStringLiteral("Mecha night");
  room.password = QStringLiteral("pw");
  QVERIFY(room.validate().isEmpty());
  const QJsonObject shared = room.toJson();
  QCOMPARE(shared.value("roomName").toString(), QStringLiteral("Mecha night"));
  QCOMPARE(shared.value("roomPassword").toString(), QStringLiteral("pw"));
  QCOMPARE(shared.value("scoreType").toInt(), 3);
  QCOMPARE(shared.value("answerType").toInt(), 1);
}

void CoreTests::lobbyFollowsTheCustomQuiz() {
  QJsonObject info = sampleLobby();
  info.insert("communityMode", true);
  info.insert("customQuizDescription", QJsonObject{{"name", "Mecha"}});
  Lobby lobby = Lobby::fromJson(info, "Aki");
  QVERIFY(lobby.communityMode);
  QCOMPARE(lobby.customQuizName, QStringLiteral("Mecha"));
  lobby.apply("custom quiz selected", {{"quizDescription", QJsonObject{{"name", "Idols"}}}});
  QCOMPARE(lobby.customQuizName, QStringLiteral("Idols"));
  lobby.apply("Room Settings Changed", {{"changes", QJsonObject{}}, {"communityMode", false}});
  QVERIFY(!lobby.communityMode);
  QVERIFY(lobby.customQuizName.isEmpty());
}

QTEST_APPLESS_MAIN(CoreTests)
#include "core_tests.moc"
