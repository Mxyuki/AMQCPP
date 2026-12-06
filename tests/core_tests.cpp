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
#include "AvatarCatalog.h"
#include "PlayerProgress.h"
#include "Quiz.h"
#include "QuizSchedule.h"
#include "Ranked.h"
#include "TeamPalette.h"
#include "Room.h"
#include "SeatPages.h"
#include "SecretBox.h"
#include "ServerText.h"
#include "SettingCode.h"
#include "SongImport.h"
#include "SongInfo.h"
#include "SongLibrary.h"
#include "SongRecords.h"
#include "TrainingDeck.h"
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
  void settingCodesMatchAmq();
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
  void songInfoReadsTheReveal();
  void gameHistoryReadsOldFilesAndExports();
  void songRecordsKeepTheLastSoloAnswers();
  void songLibraryReadsTheMasterList();
  void songFilterNarrowsAndSorts();
  void songFilterSearchesComposersAndArrangers();
  void hostSettingsKeepTheAdvancedParts();
  void songImportReadsAnisongDbAndExports();
  void trainingDeckSchedulesLikeFlashCards();
  void trainingDeckBuildsTheQuizAndKeepsItsState();
  void rankedReadsTheStateAndOrdersTheRegions();
  void scheduleNamesEveryDayOfTheWeek();
  void quizSplitsPlayersIntoGroups();
  void lobbyTracksTheThemedTeam();
  void seatPagesKeepTeamsTogether();
  void quizPlaysHintsChoicesAndPoses();
  void progressFollowsTheServer();
  void avatarCatalogTracksSkinsAndResonance();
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
    "guessPercent": {"value": "75.17", "hidden": false},
    "list": {"listId": 3, "listUser": "Aki Chan", "listUserUrl": "Aki Chan"},
    "badges": [{"fileName": "b.webp", "slot": 7}, {"fileName": "a.webp", "slot": 1}]})").object());
  QCOMPARE(profile.level, 12);
  QCOMPARE(profile.songCount.value, QString("158935"));
  QVERIFY(profile.songCount.hidden);
  QCOMPARE(profile.listName(), QString("MyAnimeList"));
  QCOMPARE(profile.listUrl(), QString("https://myanimelist.net/profile/Aki%20Chan"));
  const QVariantMap shown = profile.toVariantMap();
  QVERIFY(shown.value("centerBadge").toString().endsWith("a.webp"));
  QCOMPARE(shown.value("leftBadges").toList().size(), 4);
  QVERIFY(shown.value("rightBadges").toList().at(1).toString().endsWith("b.webp"));
  QVERIFY(shown.value("rightBadges").toList().at(0).toString().isEmpty());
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
    {"gamePlayerId": 2, "name": "Aki", "level": 12, "score": 0}]})").object(), {}, "Aki");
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
    {"gamePlayerId": 3, "name": "Ren", "teamNumber": 5}]})").object(), {}, "Aki");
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

  const QJsonObject soloRoom{{"roomSize", 1}, {"gameMode", "Solo"}};
  QCOMPARE(HostSettings::fromJson(soloRoom).toJson().value("roomSize").toInt(), HostSettings::MinPlayers);
  QVERIFY(!HostSettings::fromJson(soloRoom).changesFrom(soloRoom).contains("roomSize"));
}

// The codes below come from AMQ's own settingSerilizer.js, run on the same settings.
void CoreTests::settingCodesMatchAmq() {
  const QString defaultCode =
      "m080k1111111001130k000011100000000k11111111111100k011o000000f152143331110000k012r02i0a8c533a11002s011111011111"
      "002s0111002s01a111111111102a111111111050017pr11hg1ka03-11111--";
  QCOMPARE(SettingCode::encode(HostSettings::defaults().toJson()), defaultCode);
  const auto defaults = SettingCode::decode(defaultCode);
  QVERIFY(defaults);
  QCOMPARE(HostSettings::fromJson(*defaults).toJson(), HostSettings::defaults().toJson());

  const QString customCode =
      "m0c191111111001130k000011100u0a000511111111111110f0a0u000000f152143331110000k012r02i0a8c533a11002s01111111111"
      "10k140111002s01a111111111102a111111111050017pr01jk1k4121jp1ju03-11111031-0b42-";
  const auto custom = SettingCode::decode(customCode);
  QVERIFY(custom);
  QCOMPARE(custom->value("roomSize").toInt(), 12);
  QCOMPARE(custom->value("numberOfSongs").toInt(), 45);
  QVERIFY(custom->value("songDifficulity").toObject().value("advancedOn").toBool());
  QCOMPARE(custom->value("songType").toObject().value("advancedValue").toObject().value("openings").toInt(), 30);
  QCOMPARE(custom->value("vintage").toObject().value("advancedValueList").toArray().size(), 1);
  QCOMPARE(custom->value("tags").toArray().first().toObject().value("id").toInt(), 400);
  QVERIFY(custom->value("guessTime").toObject().value("randomOn").toBool());
  QCOMPARE(SettingCode::encode(*custom), customCode);
  const QVariantMap form = HostSettings::fromJson(*custom).toVariant();
  QCOMPARE(HostSettings::fromVariant(form, HostSettings::defaults()).toJson().value("tags"), custom->value("tags"));

  QVERIFY(!SettingCode::decode("m0c1"));
  QVERIFY(!SettingCode::decode("not a code"));
  QVERIFY(!SettingCode::decode(""));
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
    "settings": {"voteSkipGuess": 1, "voteSkipReplay": 0, "useWatched": 1, "useCompleted": true,
                 "useOnHold": 0, "useDropped": false, "usePlanning": 1}})").object();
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
    SongInfo info;
    info.animeEnglish = "Anime";
    info.name = "Song";
    GameHistory::Song song{info, "Anime", index % 2 == 0};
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

namespace {

QJsonObject sampleSongInfo() {
  return QJsonDocument::fromJson(R"({"annSongId": 11, "annId": 22, "animeNames": {"english": "Dogs", "romaji": "Inu"},
    "songName": "Bark", "artist": "Pup", "type": 1, "typeNumber": 2, "animeType": "TV",
    "vintage": {"data": {"year": 2011}, "key": "song_library.anime_entry.vintage.spring"}, "animeDifficulty": 26.22,
    "siteIds": {"annId": 22, "malId": 33, "aniListId": 44, "kitsuId": 55},
    "videoTargetMap": {"catbox": {"0": "a.mp3", "480": "b.webm", "720": "c.webm"}}})").object();
}

SongRecords::Play playOf(int annSongId, bool correct, int others, int minute) {
  SongInfo song;
  song.annSongId = annSongId;
  song.animeEnglish = QStringLiteral("Anime %1").arg(annSongId);
  return {song, QStringLiteral("Answer %1").arg(minute), correct, others, 2,
          QDateTime(QDate(2026, 1, 1), QTime(12, minute), QTimeZone::UTC)};
}

QByteArray sampleMasterList() {
  return R"({"masterListId": "2026-1",
    "animeMap": {"1": {"annId": 1, "category": {"name": "TV"}, "year": 2011, "seasonId": 1,
                       "mainNames": {"EN": "Dog Days", "JA": "Inu no Hibi"},
                       "names": [{"language": "EN", "name": "Dog Days"}, {"language": "JA", "name": "Inu no Hibi"}],
                       "songLinks": {"OP": [{"annSongId": 10, "songId": 100, "type": 1, "number": 1}],
                                     "ED": [{"annSongId": 11, "songId": 101, "type": 2, "number": 1}], "INS": []}},
                 "2": {"annId": 2, "category": {"name": "Movie"}, "year": 2020, "seasonId": 3,
                       "mainNames": {"EN": "Cat Nights"}, "names": [{"language": "EN", "name": "Cat Nights"}],
                       "songLinks": {"OP": [], "ED": [], "INS": [{"annSongId": 20, "songId": 200, "type": 3,
                                                                  "number": 0}]}}},
    "songMap": {"100": {"songId": 100, "name": "Presenter", "songArtistId": 1, "songGroupId": null,
                        "composerArtistId": 2, "composerGroupId": null, "arrangerArtistId": null,
                        "arrangerGroupId": 5},
                "101": {"songId": 101, "name": "Night Walk", "songArtistId": null, "songGroupId": 5},
                "200": {"songId": 200, "name": "Meow", "songArtistId": 2, "songGroupId": null}},
    "artistMap": {"1": {"songArtistId": 1, "name": "Yui", "altNameLinks": [3]},
                  "2": {"songArtistId": 2, "name": "Nana", "altNameLinks": []},
                  "3": {"songArtistId": 3, "name": "Yui H.", "altNameLinks": [1]}},
    "groupMap": {"5": {"groupId": 5, "name": "Pack", "altNameLinks": [], "artistMembers": [2], "groupMembers": [6]},
                 "6": {"groupId": 6, "name": "Duo", "altNameLinks": [], "artistMembers": [1, 2],
                       "groupMembers": [5]}}})";
}

}  // namespace

void CoreTests::songInfoReadsTheReveal() {
  const SongInfo song = SongInfo::fromReveal(sampleSongInfo());
  QCOMPARE(song.annSongId, 11);
  QCOMPARE(song.malId, 33);
  QCOMPARE(song.season, 1);
  QCOMPARE(song.year, 2011);
  QCOMPARE(song.kindCode(), QString("OP2"));
  QCOMPARE(song.files.value(SongInfo::LowVideo), QString("b.webm"));

  const QJsonObject exported = song.toExportJson();
  QCOMPARE(exported.value("links").toObject().value("mp3").toString(), QString("https://files.catbox.moe/a.mp3"));
  QCOMPARE(exported.value("vintage").toString(), QString("Spring 2011"));
  QCOMPARE(exported.value("animeLinks").toObject().value("myAnimeList").toString(),
           QString("https://myanimelist.net/anime/33"));

  const SongInfo reloaded = SongInfo::fromJson(song.toJson());
  QCOMPARE(reloaded.files, song.files);
  QCOMPARE(reloaded.kitsuId, 55);
}

void CoreTests::gameHistoryReadsOldFilesAndExports() {
  const GameHistory old = GameHistory::fromJson(R"([{"played": "2026-01-01T12:00:00Z", "roomName": "Room",
    "songs": [{"animeEnglish": "Dogs", "animeRomaji": "Inu", "name": "Bark", "artist": "Pup", "kind": 2,
               "number": 1, "answer": "Dogs", "correct": true}]}])");
  QCOMPARE(old.games().first().songs.first().info.name, QString("Bark"));
  QCOMPARE(old.games().first().songs.first().info.annSongId, -1);

  GameHistory::Game game{QDateTime(QDate(2026, 1, 1), QTime(12, 0), QTimeZone::UTC), "Solo",
                         {{SongInfo::fromReveal(sampleSongInfo()), "Dogs", true}}, 1};
  const QJsonObject exported = QJsonDocument::fromJson(GameHistory::exportJson({game})).object();
  QCOMPARE(exported.value("format").toString(), QString("amq-client/games"));
  const QJsonObject exportedGame = exported.value("games").toArray().first().toObject();
  const QJsonObject song = exportedGame.value("songs").toArray().first().toObject();
  QCOMPARE(song.value("annSongId").toInt(), 11);
  QCOMPARE(song.value("songNumber").toInt(), 1);
  QCOMPARE(song.value("links").toObject().value("720").toString(), QString("https://files.catbox.moe/c.webm"));
  QVERIFY(song.value("correct").toBool());
}

void CoreTests::songRecordsKeepTheLastSoloAnswers() {
  SongRecords records;
  for (int minute = 0; minute < 7; ++minute)
    records.add(playOf(1, minute % 2 == 0, 0, minute));
  records.add(playOf(1, true, 3, 10));
  records.add(playOf(1, false, 1, 11));
  records.add(playOf(-1, true, 0, 12));

  const SongRecords::Record *record = records.find(1);
  QVERIFY(record);
  QCOMPARE(records.records().size(), 1);
  QCOMPARE(record->solo.plays, 7);
  QCOMPARE(record->solo.correct, 4);
  QCOMPARE(record->shared.plays, 2);
  QCOMPARE(record->shared.correct, 1);
  QCOMPARE(record->fewestOthers, 0);
  QCOMPARE(record->answers.size(), SongRecords::KeptAnswers);
  QCOMPARE(record->answers.first().text, QString("Answer 6"));
  QCOMPARE(record->recentCorrect(), 3);
  QCOMPARE(record->recentRate(), 60);

  records.rememberFiles(2, {{SongInfo::Audio, "x.mp3"}});
  const SongRecords reloaded = SongRecords::fromJson(records.toJson());
  QCOMPARE(reloaded.find(1)->answers.size(), SongRecords::KeptAnswers);
  QCOMPARE(reloaded.find(1)->shared.plays, 2);
  QCOMPARE(reloaded.filesOf(2).value(SongInfo::Audio), QString("x.mp3"));

  const QJsonObject exported = SongRecords::exportSong(record->song, record);
  QCOMPARE(exported.value("lastAnswers").toArray().size(), SongRecords::KeptAnswers);
  QCOMPARE(exported.value("withOthers").toObject().value("plays").toInt(), 2);
}

void CoreTests::songLibraryReadsTheMasterList() {
  SongLibrary library = SongLibrary::fromMasterList(sampleMasterList());
  QCOMPARE(library.masterId(), QString("2026-1"));
  QCOMPARE(library.size(), 3);
  const SongLibrary::Entry *ending = library.find(11);
  QVERIFY(ending);
  QCOMPARE(ending->song.artist, QString("Pack"));
  QCOMPARE(ending->song.animeRomaji, QString("Inu no Hibi"));
  QCOMPARE(ending->song.kindCode(), QString("ED1"));
  QVERIFY(ending->artistSearch.contains("nana"));

  SongRecords records;
  records.add(playOf(99, true, 0, 1));
  library.addMissing(records);
  QCOMPARE(library.size(), 4);
}

void CoreTests::songFilterNarrowsAndSorts() {
  SongLibrary library = SongLibrary::fromMasterList(sampleMasterList());
  SongRecords records;
  records.add(playOf(10, false, 0, 1));
  records.add(playOf(10, false, 0, 2));
  records.add(playOf(20, true, 4, 3));
  const auto onList = [](int annId) { return annId == 1; };
  const auto ids = [&library](const QList<qsizetype> &rows) {
    QList<int> result;
    for (qsizetype row : rows)
      result.append(library.entries().at(row).song.annSongId);
    return result;
  };

  SongFilter filter;
  QCOMPARE(ids(filter.apply(library, records, onList)), QList<int>({20, 10, 11}));
  filter.field = SongFilter::Field::Artist;
  filter.text = "yui h";
  QCOMPARE(ids(filter.apply(library, records, onList)), QList<int>({10}));
  filter.text = "nana";
  QCOMPARE(ids(filter.apply(library, records, onList)), QList<int>({20, 11}));

  filter = {};
  filter.played = SongFilter::Played::Played;
  filter.sort = SongFilter::Sort::MostPlayed;
  QCOMPARE(ids(filter.apply(library, records, onList)), QList<int>({10, 20}));
  filter.company = SongFilter::Company::AtMost;
  filter.maxOthers = 3;
  QCOMPARE(ids(filter.apply(library, records, onList)), QList<int>({10}));

  filter = {};
  filter.maxRate = 40;
  QCOMPARE(ids(filter.apply(library, records, onList)), QList<int>({10}));
  filter = {};
  filter.list = SongFilter::ListState::NotOnList;
  QCOMPARE(ids(filter.apply(library, records, onList)), QList<int>({20}));
  filter = {};
  filter.inserts = false;
  filter.endings = false;
  QCOMPARE(ids(filter.apply(library, records, onList)), QList<int>({10}));

  filter = {};
  filter.maxMembers = 1;
  QCOMPARE(ids(filter.apply(library, records, onList)), QList<int>({20, 10}));
  filter.maxMembers = 2;
  QCOMPARE(ids(filter.apply(library, records, onList)), QList<int>({20, 10, 11}));
}

void CoreTests::songFilterSearchesComposersAndArrangers() {
  const SongLibrary library = SongLibrary::fromMasterList(sampleMasterList());
  const SongRecords records;
  const auto onList = [](int) { return false; };
  const auto ids = [&library](const QList<qsizetype> &rows) {
    QList<int> result;
    for (qsizetype row : rows)
      result.append(library.entries().at(row).song.annSongId);
    return result;
  };
  QCOMPARE(library.find(10)->song.composer, QString("Nana"));
  QCOMPARE(library.find(10)->song.arranger, QString("Pack"));
  SongFilter filter;
  filter.text = "nana";
  filter.field = SongFilter::Field::Composer;
  QCOMPARE(ids(filter.apply(library, records, onList)), QList<int>({10}));
  filter.field = SongFilter::Field::Artist;
  QCOMPARE(ids(filter.apply(library, records, onList)), QList<int>({20, 11}));
  filter.text = "pack";
  filter.field = SongFilter::Field::Arranger;
  QCOMPARE(ids(filter.apply(library, records, onList)), QList<int>({10}));
}

void CoreTests::hostSettingsKeepTheAdvancedParts() {
  const HostSettings base = HostSettings::defaults();
  const HostSettings mix = HostSettings::fromVariant({{"songSelection", 2}}, base);
  QCOMPARE(mix.watchedCount, 16);
  QCOMPARE(mix.unwatchedCount, 4);
  QVERIFY(!mix.selectionAdvanced);

  const QVariantList periods{QVariantMap{{"yearFrom", 2010}, {"yearTo", 2005}, {"seasonFrom", 1}, {"seasonTo", 2}}};
  const HostSettings advanced = HostSettings::fromVariant(
      {{"roomName", "Night"}, {"selectionAdvanced", true}, {"watchedCount", 10}, {"unwatchedCount", 5}, {"randomWatchedCount", 5},
       {"typesAdvanced", true}, {"openingCount", 5}, {"insertCount", 3}, {"randomTypeCount", 12},
       {"difficultyAdvanced", true}, {"difficultyFrom", 60}, {"difficultyTo", 20}, {"difficulty", QStringList()},
       {"periods", periods}, {"movie", false}},
      base);
  QVERIFY(advanced.validate().isEmpty());
  const QJsonObject json = advanced.toJson();
  const QJsonObject selection = json.value("songSelection").toObject().value("advancedValue").toObject();
  QCOMPARE(selection.value("unwatched").toInt(), 5);
  // Inserts are unticked by default: their count goes to the random share.
  const QJsonObject types = json.value("songType").toObject().value("advancedValue").toObject();
  QCOMPARE(types.value("openings").toInt(), 5);
  QCOMPARE(types.value("inserts").toInt(), 0);
  QCOMPARE(types.value("random").toInt(), 15);
  const QJsonObject difficulty = json.value("songDifficulity").toObject();
  QVERIFY(difficulty.value("advancedOn").toBool());
  QCOMPARE(difficulty.value("advancedValue").toArray(), QJsonArray({20, 60}));
  const QJsonArray periodList = json.value("vintage").toObject().value("advancedValueList").toArray();
  QCOMPARE(periodList.size(), 1);
  QCOMPARE(periodList.first().toObject().value("years").toArray(), QJsonArray({2005, 2010}));
  QVERIFY(!json.value("type").toObject().value("movie").toBool());

  const HostSettings reread = HostSettings::fromJson(json);
  QVERIFY(reread.selectionAdvanced);
  QVERIFY(reread.typesAdvanced);
  QCOMPARE(reread.watchedCount, 10);
  QCOMPARE(reread.periods.size(), 1);
  QVERIFY(!HostSettings::fromJson(mix.toJson()).selectionAdvanced);

  const HostSettings wrong =
      HostSettings::fromVariant({{"selectionAdvanced", true}, {"watchedCount", 3}, {"tv", false}, {"movie", false},
                                 {"ova", false}, {"ona", false}, {"special", false}},
                                base);
  QVERIFY(wrong.validate().contains("selectionCounts"));
  QVERIFY(wrong.validate().contains("animeTypes"));
}

void CoreTests::songImportReadsAnisongDbAndExports() {
  const QByteArray anisongDb = R"([{"annId": 269, "annSongId": 744, "animeENName": "Vandread",
      "animeJPName": "Vandread", "animeVintage": "Fall 2000", "animeType": "TV",
      "linked_ids": {"myanimelist": 180, "anilist": 180, "kitsu": 157}, "songType": "Opening 1",
      "songName": "TRUST", "songArtist": "Salia", "songComposer": "Yasunori Iwasaki", "songDifficulty": 31,
      "HQ": "hxojwp.webm", "MQ": null, "audio": "xlae1r.mp3"},
      {"annSongId": 6296, "songType": "Insert Song", "songName": "Amai Yume"}, {"songName": "no id"}])";
  const QList<SongInfo> songs = SongImport::parse(anisongDb);
  QCOMPARE(songs.size(), 2);
  QCOMPARE(songs.first().annSongId, 744);
  QCOMPARE(songs.first().kindCode(), QString("OP1"));
  QCOMPARE(songs.first().season, 3);
  QCOMPARE(songs.first().year, 2000);
  QCOMPARE(songs.first().composer, QString("Yasunori Iwasaki"));
  QCOMPARE(songs.first().files.value(SongInfo::HighVideo), QString("hxojwp.webm"));
  QVERIFY(!songs.first().files.contains(SongInfo::LowVideo));
  QCOMPARE(songs.last().kind, int(SongInfo::Insert));

  const GameHistory::Game game{QDateTime::currentDateTimeUtc(), "Solo",
                               {{SongInfo::fromReveal(sampleSongInfo()), "", true}}};
  const QList<SongInfo> exported = SongImport::parse(GameHistory::exportJson({game}));
  QCOMPARE(exported.size(), 1);
  QCOMPARE(exported.first().annSongId, 11);
  QCOMPARE(exported.first().files.value(SongInfo::HighVideo), QString("c.webm"));
  QCOMPARE(exported.first().kindCode(), QString("OP2"));

  QCOMPARE(SongImport::parse("[5, 6]").size(), 2);
  QVERIFY(SongImport::parse("{}").isEmpty());
}

void CoreTests::trainingDeckSchedulesLikeFlashCards() {
  TrainingDeck deck;
  SongInfo first, second, third;
  first.annSongId = 1;
  second.annSongId = 2;
  third.annSongId = 3;
  QCOMPARE(deck.add({first, second, third, first}), 3);
  const auto sorted = [](QList<int> ids) {
    std::sort(ids.begin(), ids.end());
    return ids;
  };

  const QDateTime day0(QDate(2026, 3, 2), QTime(20, 0));
  QCOMPARE(deck.newLimit(day0), TrainingDeck::MaxNewPerDay);
  QCOMPARE(sorted(deck.nextRun(day0)), QList<int>({1, 2, 3}));
  deck.review(1, true, day0);
  deck.review(2, false, day0);
  QCOMPARE(sorted(deck.nextRun(day0)), QList<int>({2, 3}));
  QCOMPARE(deck.due(day0).learning, 1);
  QCOMPARE(deck.goal(day0).done, 2);
  QCOMPARE(deck.goal(day0).left, 2);

  const QDateTime day1 = day0.addDays(1);
  QCOMPARE(deck.goal(day1).done, 0);
  QCOMPARE(sorted(deck.nextRun(day1)), QList<int>({1, 2, 3}));
  deck.review(1, true, day1);
  QCOMPARE(deck.find(1)->intervalDays, 3);
  deck.review(1, false, day1.addDays(3));
  QCOMPARE(deck.find(1)->lapses, 1);
  QCOMPARE(deck.find(1)->state, TrainingDeck::State::Learning);
  QVERIFY(deck.find(1)->ease < TrainingDeck::StartEase);

  // A song always guessed still comes back within the longest wait.
  QDateTime when = day1;
  for (int i = 0; i < 20; ++i) {
    deck.review(3, true, when);
    when = deck.find(3)->due;
  }
  QCOMPARE(deck.find(3)->intervalDays, TrainingDeck::MaxIntervalDays);

  const TrainingDeck::Stats stats = deck.stats();
  QCOMPARE(stats.total, 3);
  QCOMPARE(stats.mature, 1);
  QVERIFY(stats.retention > 0);
}

void CoreTests::trainingDeckBuildsTheQuizAndKeepsItsState() {
  const QJsonObject save = TrainingDeck::quizSave("Openings", {30, 10, 20});
  const QJsonObject rules = save.value("ruleBlocks").toArray().first().toObject();
  QVERIFY(!rules.value("randomOrder").toBool());
  QCOMPARE(rules.value("songCount").toInt(), 3);
  QCOMPARE(rules.value("blocks").toArray().at(1).toObject().value("annSongId").toInt(), 10);

  TrainingDecks decks;
  TrainingDeck &deck = decks.create("Openings", QDateTime::currentDateTime());
  SongInfo song;
  song.annSongId = 7;
  song.name = "Song";
  deck.add({song});
  decks.quizId = 99;
  deck.review(7, true, QDateTime::currentDateTime());
  const QString id = deck.id;

  TrainingDecks reread = TrainingDecks::fromJson(decks.toJson());
  const TrainingDeck *copy = reread.find(id);
  QVERIFY(copy);
  QCOMPARE(reread.quizId, 99);
  QCOMPARE(copy->find(7)->state, TrainingDeck::State::Review);
  QCOMPARE(copy->find(7)->song.name, QString("Song"));
  reread.remove(id);
  QVERIFY(reread.decks().isEmpty());

  const TrainingDecks older = TrainingDecks::fromJson(R"([{"id": "a", "name": "A", "quizId": 5},
                                                         {"id": "b", "name": "B", "quizId": 6}])");
  QCOMPARE(older.decks().size(), 2);
  QCOMPARE(older.quizId, 5);
  QCOMPARE(older.staleQuizIds, QList<int>({6}));
}

void CoreTests::rankedReadsTheStateAndOrdersTheRegions() {
  const auto themed = Ranked::Status::fromJson(QJsonDocument::fromJson(
      R"({"state": 10, "serieId": null, "games": {"novice": 0, "expert": 1}})").object());
  QVERIFY(themed.themed());
  QVERIFY(themed.joinable());
  QVERIFY(themed.live());
  QVERIFY(!themed.running());
  QVERIFY(!themed.noviceOpen);
  QVERIFY(themed.expertOpen);
  QVERIFY(!Ranked::Status::fromJson(QJsonObject{{"state", 8}}).joinable());
  QVERIFY(Ranked::Status::fromJson(QJsonObject{{"state", 6}}).championship());

  const QDateTime monday(QDate(2026, 12, 7), QTime(12, 0), QTimeZone::UTC);
  const QList<Ranked::Series> series = Ranked::upcoming(monday, false);
  QCOMPARE(series.size(), 3);
  QCOMPARE(series.at(0).region, Ranked::Region::Central);
  QCOMPARE(series.at(0).start, QDateTime(QDate(2026, 12, 7), QTime(19, 30), QTimeZone::UTC));
  QCOMPARE(series.at(1).region, Ranked::Region::West);
  QCOMPARE(series.at(1).start, QDateTime(QDate(2026, 12, 8), QTime(2, 30), QTimeZone::UTC));
  QCOMPARE(series.at(2).region, Ranked::Region::East);
  QCOMPARE(series.at(2).start, QDateTime(QDate(2026, 12, 8), QTime(11, 30), QTimeZone::UTC));

  const QDateTime thursday(QDate(2026, 12, 10), QTime(0, 0), QTimeZone::UTC);
  const QList<Ranked::Series> rest = Ranked::upcoming(thursday, true);
  QCOMPARE(rest.constLast().region, Ranked::Region::Central);
  QCOMPARE(rest.constLast().start, QDateTime(QDate(2026, 12, 11), QTime(19, 30), QTimeZone::UTC));
  QCOMPARE(Ranked::joinRequest(Ranked::Mode::Novice).value("rankedTypeId").toInt(), 1);
}

void CoreTests::scheduleNamesEveryDayOfTheWeek() {
  QuizSchedule schedule;
  schedule.apply(QJsonDocument::fromJson(R"({"year": 2026, "week": 48, "themedQuizzes": [
      {"day": 3, "name": "Mecha", "description": "Robots."}]})").object());
  const QList<QuizSchedule::Day> &days = schedule.days();
  QCOMPARE(days.size(), 7);
  QCOMPARE(days.at(0).date, QDate(2026, 11, 23));
  QCOMPARE(days.at(0).type, QuizSchedule::Day::Type::Ranked);
  QCOMPARE(days.at(2).type, QuizSchedule::Day::Type::Themed);
  QCOMPARE(days.at(2).name, QString("Mecha"));
  QCOMPARE(days.at(2).description, QString("Robots."));
  QCOMPARE(days.at(5).type, QuizSchedule::Day::Type::Championship);
  QCOMPARE(days.at(6).type, QuizSchedule::Day::Type::RestDay);
  QCOMPARE(QuizSchedule::rankedTypeOf(QDate(2026, 12, 26)), QuizSchedule::Day::Type::Championship);
  QCOMPARE(QuizSchedule::rankedTypeOf(QDate(2026, 12, 19)), QuizSchedule::Day::Type::Ranked);
  QCOMPARE(QuizSchedule::requestFor(1, 2025).value("week").toInt(), 1);
}

void CoreTests::quizSplitsPlayersIntoGroups() {
  Quiz quiz = Quiz::fromJson(QJsonDocument::fromJson(R"({"groupSlotMap": {"1": [0, 1], "2": [2, 3]}, "players": [
      {"gamePlayerId": 0, "name": "A"}, {"gamePlayerId": 1, "name": "B"},
      {"gamePlayerId": 2, "name": "Me"}, {"gamePlayerId": 3, "name": "D"}]})").object(),
                             {}, "Me");
  QCOMPARE(quiz.groupCount(), 2);
  QCOMPARE(quiz.selfGroup(), 2);

  quiz.apply("player answers", QJsonDocument::fromJson(R"({"answers": [
      {"gamePlayerId": 1, "answer": "Naruto"}, {"gamePlayerId": 2, "answer": "Bleach"}]})").object());
  quiz.apply("answer results", QJsonDocument::fromJson(R"({"groupMap": {"1": [2, 0], "2": [1, 3]}, "players": [
      {"gamePlayerId": 1, "correct": true, "score": 1}, {"gamePlayerId": 2, "correct": false, "score": 0}],
      "songInfo": {}})").object());
  QCOMPARE(quiz.selfGroup(), 1);
  quiz.apply("play next song", QJsonObject{{"songNumber", 2}, {"time", 20}});
  const Quiz::Player &friendPlayer = quiz.players.at(1);
  QVERIFY(friendPlayer.answer.isEmpty());
  QCOMPARE(friendPlayer.lastAnswer, QString("Naruto"));
  QVERIFY(friendPlayer.lastKnown);
  QVERIFY(friendPlayer.lastCorrect);
  QVERIFY(!quiz.players.at(2).lastCorrect);
}

void CoreTests::lobbyTracksTheThemedTeam() {
  Lobby lobby = Lobby::fromJson(QJsonDocument::fromJson(R"({"inLobby": true, "settings": {"gameMode": "Themed"},
      "players": [{"gamePlayerId": 0, "name": "Me"}]})").object(),
                                "Me");
  QVERIFY(lobby.isThemed());
  QVERIFY(lobby.isDaily());
  QVERIFY(!lobby.started);
  QVERIFY(!lobby.themedTeam);

  lobby.apply("Update Themed Team", QJsonDocument::fromJson(R"({"description": {"hostName": "Me",
      "players": [{"name": "Me"}, {"name": "Mika"}], "maxTeamSize": 4, "teamCode": "K7Q2X", "public": true}})")
                                        .object());
  QVERIFY(lobby.themedTeam);
  QCOMPARE(lobby.themedTeam->code, QString("K7Q2X"));
  QCOMPARE(lobby.themedTeam->members, QStringList({"Me", "Mika"}));
  QCOMPARE(lobby.themedTeam->maxSize, 4);
  QVERIFY(lobby.themedTeam->isPublic);
  lobby.apply("Leave Themed Team", {});
  QVERIFY(!lobby.themedTeam);

  const Lobby running = Lobby::fromJson(QJsonDocument::fromJson(R"({"settings": {"gameMode": "Ranked"},
      "quizState": {"players": []}})").object(),
                                        "Me");
  QVERIFY(running.isRanked());
  QVERIFY(running.started);
}

void CoreTests::seatPagesKeepTeamsTogether() {
  using SeatPages::Seat;
  QList<Seat> solo;
  for (int id = 0; id < 10; ++id)
    solo.append({id, 0, 0});
  QCOMPARE(SeatPages::split(solo, 8).size(), 2);
  QCOMPARE(SeatPages::split(solo, 8).last(), QList<int>({8, 9}));

  // Five and three share a page.
  QList<Seat> fiveAndThree;
  for (int id = 0; id < 5; ++id)
    fiveAndThree.append({id, 1, 10});
  for (int id = 5; id < 8; ++id)
    fiveAndThree.append({id, 2, 5});
  QCOMPARE(SeatPages::split(fiveAndThree, 8).size(), 1);

  // Six first, then two teams level in second place: the team of two fits beside the six, the three go on.
  QList<Seat> tied;
  for (int id = 0; id < 6; ++id)
    tied.append({id, 1, 10});
  for (int id = 10; id < 13; ++id)
    tied.append({id, 2, 4});
  tied.append({20, 3, 4});
  tied.append({21, 3, 4});
  const QList<QList<int>> pages = SeatPages::split(tied, 8);
  QCOMPARE(pages.size(), 2);
  QCOMPARE(pages.first(), QList<int>({0, 1, 2, 3, 4, 5, 20, 21}));
  QCOMPARE(pages.last(), QList<int>({10, 11, 12}));

  // Without the tie the three would not move ahead of the two.
  tied[6].score = tied[7].score = tied[8].score = 6;
  QCOMPARE(SeatPages::split(tied, 8).at(1), QList<int>({10, 11, 12, 20, 21}));
}

void CoreTests::quizPlaysHintsChoicesAndPoses() {
  const QJsonObject settings = QJsonDocument::fromJson(R"({"scoreType": 2, "hintSetup": {"songPoints": 5,
      "nameCost": 2, "infoCost": 1, "multipleChoiceCost": 4, "audioCost": 3, "tinyVideoCost": 3, "blurVideoCost": 3},
      "guessMode": {"song": true, "tinyVideo": false, "blurVideo": true}})").object();
  Quiz quiz = Quiz::fromJson(QJsonDocument::fromJson(R"({"players": [{"gamePlayerId": 1, "name": "Hana",
      "avatarInfo": {"avatar": {"avatarName": "Hibiki", "colorName": "Animated", "animated": 1,
      "animatedHeadColorName": "red"}, "background": {"backgroundVert": "hibiki_vert.svg"}}},
      {"gamePlayerId": 2, "name": "Aki"}]})").object(), settings, "Aki");
  QVERIFY(quiz.rules.hints());
  QCOMPARE(quiz.rules.offeredHints(), QList<QuizRules::HintId>({QuizRules::HintId::Name, QuizRules::HintId::Info,
                                                                 QuizRules::HintId::MultipleChoice,
                                                                 QuizRules::HintId::TinyVideo}));
  QCOMPARE(quiz.players.first().background, QString("hibiki_vert.svg"));
  QVERIFY(quiz.players.first().avatar.headUrl().toString().contains("/red/"));

  quiz.apply("play next song", QJsonDocument::fromJson(R"({"songNumber": 1, "time": 20,
      "multipleChoiceNames": [{"english": "Bleach", "romaji": "Bleach"}, {"english": "Attack on Titan",
      "romaji": "Shingeki no Kyojin"}]})").object());
  QCOMPARE(quiz.hint.songValue, 5);
  QCOMPARE(quiz.choices.size(), 2);
  QCOMPARE(quiz.choices.last().romaji, QString("Shingeki no Kyojin"));
  QCOMPARE(quiz.players.first().pose, CdnImage::Pose::Thinking);

  quiz.apply("quiz hint used", QJsonObject{{"hintId", 1}, {"songValue", 3}});
  quiz.apply("quiz name hint", QJsonObject{{"hint", "B_e_c_"}});
  quiz.apply("quiz song hint", QJsonDocument::fromJson(R"({"songInfo": {"artist": "Orange Range",
      "songName": "Asterisk", "type": 1, "typeNumber": 1}})").object());
  quiz.apply("quiz player hint used", QJsonObject{{"gamePlayerIds", QJsonArray{1}}, {"hintId", 1}});
  QCOMPARE(quiz.hint.songValue, 3);
  QVERIFY(quiz.hint.used.contains(QuizRules::HintId::Name));
  QCOMPARE(quiz.hint.animeName, QString("B_e_c_"));
  QCOMPARE(quiz.hint.info.artist, QString("Orange Range"));
  QVERIFY(quiz.players.first().usedHints.contains(QuizRules::HintId::Name));

  quiz.apply("player answered", QJsonArray{QJsonObject{{"gamePlayerIds", QJsonArray{1}}}});
  QCOMPARE(quiz.players.first().pose, CdnImage::Pose::Waiting);
  quiz.apply("answer results", QJsonDocument::fromJson(R"({"players": [
      {"gamePlayerId": 1, "correct": false, "pose": 6, "score": 0},
      {"gamePlayerId": 2, "correct": true, "pose": 5, "score": 1}]})").object());
  QCOMPARE(quiz.players.first().pose, CdnImage::Pose::Confused);
  QCOMPARE(quiz.players.last().pose, CdnImage::Pose::Right);

  quiz.apply("play next song", QJsonObject{{"songNumber", 2}, {"time", 20}});
  QVERIFY(quiz.choices.isEmpty());
  QVERIFY(quiz.hint.used.isEmpty());
  QVERIFY(quiz.players.first().usedHints.isEmpty());
}

void CoreTests::progressFollowsTheServer() {
  PlayerProgress progress = PlayerProgress::fromLogin(QJsonDocument::fromJson(R"({"level": 10, "tickets": 14,
      "avatarTokens": 1, "credits": 43089, "rhythm": 2,
      "xpInfo": {"xpForLevel": 5000, "xpIntoLevel": 3396, "lastGain": 0}})").object());
  QCOMPARE(progress.level, 10);
  QCOMPARE(progress.notes, 43089);
  QVERIFY(qAbs(progress.xpRatio() - 0.6792) < 0.0001);
  QVERIFY(progress.apply("ticket update", QJsonObject{{"tickets", 20}}));
  QCOMPARE(progress.tickets, 20);
  QCOMPARE(progress.avatarTokens, 1);
  QVERIFY(progress.apply("quiz xp credit gain", QJsonDocument::fromJson(R"({"level": 11, "credit": 43200,
      "tickets": 21, "xpInfo": {"xpForLevel": 5200, "xpIntoLevel": 100, "lastGain": 1804}})").object()));
  QCOMPARE(progress.level, 11);
  QCOMPARE(progress.notes, 43200);
  QCOMPARE(progress.lastGain, 1804);
  QVERIFY(!progress.apply("quiz answer", {}));
}

void CoreTests::avatarCatalogTracksSkinsAndResonance() {
  AvatarCatalog catalog = AvatarCatalog::fromLogin(QJsonDocument::fromJson(R"({
      "defaultAvatars": [{"characterId": 1, "avatars": [{"avatarId": 80, "avatarName": "Hibiki",
        "outfitName": "Spring", "optionName": "Hat", "defaultColorId": 1, "tierId": 4, "notePrice": 0,
        "active": 1, "world": "Alpha 1", "badgeFileName": "Hibiki.webp", "colors": [
          {"colorId": 1, "name": "red", "tierId": null, "active": 1, "animated": 0, "backgroundVert": "a.svg"},
          {"colorId": 2, "name": "blue", "tierId": 3, "active": 1, "animated": 0, "price": 500,
           "backgroundVert": "b.svg"}]}]}],
      "unlockedDesigns": {"80": {"1": true}},
      "favoriteAvatars": [{"favoriteId": 7, "avatar": {"avatarId": 80, "colorId": 1, "optionActive": true},
                           "background": {"avatarId": 80, "colorId": 1}}],
      "resonanceState": {"avatarId": 80, "colorId": 2, "badges": [], "resonancePoints": 15,
                         "resonanceTarget": 200},
      "rollTargets": [{"id": 2, "name": "Hibiki", "fileName": "Hibiki.webp"}]})").object());
  QCOMPARE(catalog.skins().size(), 2);
  const AvatarSkin *spring = catalog.find(80, 1);
  QVERIFY(spring);
  QCOMPARE(spring->tier, int(AvatarSkin::Legendary));
  QCOMPARE(spring->outfitTitle(), QStringLiteral("Spring Hibiki"));
  QCOMPARE(catalog.find(80, 2)->tier, int(AvatarSkin::Epic));
  QCOMPARE(catalog.find(80, 2)->notePrice, 500);
  QVERIFY(catalog.owns(80, 1));
  QVERIFY(!catalog.owns(80, 2));
  QCOMPARE(catalog.favoriteId(80, 1), 7);
  QVERIFY(catalog.canTarget(*catalog.find(80, 2)));
  QVERIFY(!catalog.canTarget(*spring));

  const Resonance &resonance = catalog.resonance();
  QCOMPARE(resonance.rollsLeft(false), 185);
  QCOMPARE(resonance.rollsLeft(true), 93);
  // 20 tickets missing from level 18: levels 19 and 20 bring 1 + 6, levels 21 to 29 nine more, level 30 the rest.
  QCOMPARE(TicketEconomy::levelsToEarn(18, 20), 12);
  QCOMPARE(TicketEconomy::levelsToEarn(18, 0), 0);

  QVERIFY(catalog.apply("remove favorite avatar", QJsonObject{{"favoriteId", 7}}));
  QVERIFY(!catalog.isFavorite(80, 1));
  QVERIFY(catalog.apply("unlock avatar", QJsonDocument::fromJson(
      R"({"succ": true, "unlockedAvatars": [{"avatarId": 80, "colorId": 2, "characterId": 1}]})").object()));
  QVERIFY(catalog.owns(80, 2));
  QVERIFY(catalog.apply("ticket roll result", QJsonDocument::fromJson(
      R"({"resonanceState": {"resonancePoints": 16, "resonanceTarget": 0}})").object()));
  QVERIFY(!catalog.resonance().hasTarget());

  const RollReward emote = RollReward::fromJson(QJsonDocument::fromJson(
      R"({"type": "emote", "tier": 2, "rhythm": 60, "description": {"name": "shiBlob"}})").object());
  QCOMPARE(emote.kind, RollReward::Kind::Emote);
  QCOMPARE(emote.rhythm, 60);
  QCOMPARE(emote.pictureFile, QStringLiteral("shiBlob"));
}

QTEST_APPLESS_MAIN(CoreTests)

#include "core_tests.moc"
