#include "HostSettings.h"

#include <QJsonArray>
#include <QJsonDocument>

namespace {

// The default room of AMQ's own host window, key for key.
constexpr auto DefaultSettingsJson = R"({
  "roomName": "", "privateRoom": false, "password": "", "roomSize": 8, "teamSize": 1, "numberOfSongs": 20,
  "modifiers": {"skipGuessing": true, "skipReplay": true, "queueing": true, "duplicates": true, "lootDropping": true,
                "rebroadcastSongs": true, "dubSongs": false, "fullSongRange": false, "quizJoin": true},
  "songPool": 1,
  "songSelection": {"standardValue": 3, "advancedValue": {"watched": 20, "unwatched": 0, "random": 0}},
  "watchedDistribution": 1,
  "songType": {"standardValue": {"openings": true, "endings": true, "inserts": false},
               "advancedValue": {"openings": 0, "endings": 0, "inserts": 0, "random": 20}},
  "openingCategories": {"instrumental": true, "chanting": true, "character": true, "standard": true},
  "endingCategories": {"instrumental": true, "chanting": true, "character": true, "standard": true},
  "insertCategories": {"instrumental": true, "chanting": true, "character": true, "standard": true},
  "guessTime": {"randomOn": false, "standardValue": 20, "randomValue": [1, 60]},
  "extraGuessTime": {"randomOn": false, "standardValue": 0, "randomValue": [0, 15]},
  "scoreType": 1,
  "hintSetup": {"songPoints": 5, "nameCost": 2, "infoCost": 1, "multipleChoiceCost": 4, "audioCost": 3,
                "tinyVideoCost": 3, "blurVideoCost": 3},
  "showSelection": 1, "answeringMode": 1,
  "guessMode": {"song": true, "tinyVideo": false, "blurVideo": false},
  "inventorySize": {"randomOn": false, "standardValue": 20, "randomValue": [1, 99]},
  "lootingTime": {"randomOn": false, "standardValue": 90, "randomValue": [10, 300]},
  "lives": 5, "bossLives": 3, "bossPowerUps": 3, "bossMaxSongs": 10,
  "samplePoint": {"randomOn": true, "standardValue": 1, "randomValue": [0, 100]},
  "playbackSpeed": {"randomOn": false, "standardValue": 1, "randomValue": [true, true, true, true]},
  "songDifficulity": {"advancedOn": false,
                      "standardValue": {"beginner": true, "easy": true, "medium": true, "hard": true, "expert": true},
                      "advancedValue": [0, 100]},
  "songPopularity": {"advancedOn": false, "standardValue": {"disliked": true, "mixed": true, "liked": true},
                     "advancedValue": [0, 100]},
  "playerScore": {"advancedOn": false, "standardValue": [1, 10],
                  "advancedValue": [true, true, true, true, true, true, true, true, true, true]},
  "animeScore": {"advancedOn": false, "standardValue": [2, 10],
                 "advancedValue": [true, true, true, true, true, true, true, true, true]},
  "animePopularity": {"advancedOn": false, "standardValue": 5, "advancedValue": [1, 9999]},
  "vintage": {"standardValue": {"years": [1924, 2026], "seasons": [0, 3]}, "advancedValueList": []},
  "type": {"tv": true, "movie": true, "ova": true, "ona": true, "special": true},
  "genre": [], "tags": [], "gameMode": "Multiplayer"
})";

constexpr auto MultiplayerMode = "Multiplayer";
constexpr auto SoloMode = "Solo";
// AMQ's client names every solo room this way; the name is never shown to anyone else.
constexpr auto SoloRoomName = "Solo";
constexpr auto RandomSelection = 1;

const QStringList &difficultyLevels() {
  static const QStringList levels{QStringLiteral("beginner"), QStringLiteral("easy"), QStringLiteral("medium"),
                                  QStringLiteral("hard"), QStringLiteral("expert")};
  return levels;
}

QJsonObject defaultJson() {
  return QJsonDocument::fromJson(DefaultSettingsJson).object();
}

QJsonObject merged(QJsonObject base, const QJsonObject &changes) {
  for (auto it = changes.begin(); it != changes.end(); ++it)
    base.insert(it.key(), it.value());
  return base;
}

}  // namespace

HostSettings HostSettings::defaults() {
  return fromJson(defaultJson());
}

HostSettings HostSettings::fromJson(const QJsonObject &settings) {
  HostSettings result;
  result.m_base = merged(defaultJson(), settings);
  const QJsonObject &s = result.m_base;
  const QJsonObject modifiers = s.value("modifiers").toObject();
  const QJsonObject kinds = s.value("songType").toObject().value("standardValue").toObject();
  const QJsonObject levels = s.value("songDifficulity").toObject().value("standardValue").toObject();

  result.roomName = s.value("roomName").toString();
  result.isPrivate = s.value("privateRoom").toBool();
  result.password = s.value("password").toString();
  result.solo = s.value("gameMode").toString() == QLatin1String(SoloMode);
  result.roomSize = s.value("roomSize").toInt(8);
  result.numberOfSongs = s.value("numberOfSongs").toInt(20);
  result.teamSize = s.value("teamSize").toInt(1);
  result.guessSeconds = s.value("guessTime").toObject().value("standardValue").toInt(20);
  result.openings = kinds.value("openings").toBool();
  result.endings = kinds.value("endings").toBool();
  result.inserts = kinds.value("inserts").toBool();
  result.songSelection = s.value("songSelection").toObject().value("standardValue").toInt(3);
  for (const QString &level : difficultyLevels()) {
    if (levels.value(level).toBool())
      result.difficulty.append(level);
  }
  result.scoreType = s.value("scoreType").toInt(1);
  result.answeringMode = s.value("answeringMode").toInt(1);
  result.lives = s.value("lives").toInt(5);
  result.skipGuessing = modifiers.value("skipGuessing").toBool();
  result.skipReplay = modifiers.value("skipReplay").toBool();
  result.queueing = modifiers.value("queueing").toBool();
  result.duplicates = modifiers.value("duplicates").toBool();
  result.rebroadcastSongs = modifiers.value("rebroadcastSongs").toBool();
  result.dubSongs = modifiers.value("dubSongs").toBool();
  result.fullSongRange = modifiers.value("fullSongRange").toBool();
  result.quizJoin = modifiers.value("quizJoin").toBool();
  return result;
}

HostSettings HostSettings::fromVariant(const QVariantMap &form, const HostSettings &base) {
  HostSettings result = base;
  const auto text = [&](const char *key, QString &target) {
    if (form.contains(QLatin1String(key)))
      target = form.value(QLatin1String(key)).toString().trimmed();
  };
  const auto number = [&](const char *key, int &target) {
    if (form.contains(QLatin1String(key)))
      target = form.value(QLatin1String(key)).toInt();
  };
  const auto flag = [&](const char *key, bool &target) {
    if (form.contains(QLatin1String(key)))
      target = form.value(QLatin1String(key)).toBool();
  };
  text("roomName", result.roomName);
  flag("isPrivate", result.isPrivate);
  if (form.contains(QLatin1String("password")))
    result.password = form.value(QLatin1String("password")).toString();
  flag("solo", result.solo);
  number("roomSize", result.roomSize);
  number("numberOfSongs", result.numberOfSongs);
  number("teamSize", result.teamSize);
  number("guessSeconds", result.guessSeconds);
  flag("openings", result.openings);
  flag("endings", result.endings);
  flag("inserts", result.inserts);
  number("songSelection", result.songSelection);
  if (form.contains(QLatin1String("difficulty")))
    result.difficulty = form.value(QLatin1String("difficulty")).toStringList();
  number("scoreType", result.scoreType);
  number("answeringMode", result.answeringMode);
  number("lives", result.lives);
  flag("skipGuessing", result.skipGuessing);
  flag("skipReplay", result.skipReplay);
  flag("queueing", result.queueing);
  flag("duplicates", result.duplicates);
  flag("rebroadcastSongs", result.rebroadcastSongs);
  flag("dubSongs", result.dubSongs);
  flag("fullSongRange", result.fullSongRange);
  flag("quizJoin", result.quizJoin);
  return result;
}

QVariantMap HostSettings::toVariant() const {
  return {{"roomName", roomName},
          {"isPrivate", isPrivate},
          {"password", password},
          {"solo", solo},
          {"roomSize", roomSize},
          {"numberOfSongs", numberOfSongs},
          {"teamSize", teamSize},
          {"guessSeconds", guessSeconds},
          {"openings", openings},
          {"endings", endings},
          {"inserts", inserts},
          {"songSelection", songSelection},
          {"difficulty", difficulty},
          {"scoreType", scoreType},
          {"answeringMode", answeringMode},
          {"lives", lives},
          {"skipGuessing", skipGuessing},
          {"skipReplay", skipReplay},
          {"queueing", queueing},
          {"duplicates", duplicates},
          {"rebroadcastSongs", rebroadcastSongs},
          {"dubSongs", dubSongs},
          {"fullSongRange", fullSongRange},
          {"quizJoin", quizJoin}};
}

QVariantMap HostSettings::validate() const {
  QVariantMap errors;
  if (!solo && roomName.isEmpty())
    errors.insert("roomName", QObject::tr("Give the room a name."));
  else if (!solo && roomName.size() > MaxRoomNameLength)
    errors.insert("roomName", QObject::tr("The name can have 20 characters at most."));
  if (isPrivate && !solo && password.isEmpty())
    errors.insert("password", QObject::tr("A private room needs a password."));
  if (!openings && !endings && !inserts)
    errors.insert("songTypes", QObject::tr("Pick at least one kind of song."));
  if (difficulty.isEmpty())
    errors.insert("difficulty", QObject::tr("Pick at least one difficulty."));
  return errors;
}

QJsonObject HostSettings::toJson() const {
  QJsonObject json = m_base;
  json.insert("roomName", solo ? QString::fromLatin1(SoloRoomName) : roomName);
  json.insert("privateRoom", isPrivate && !solo);
  json.insert("password", password);
  json.insert("roomSize", roomSize);
  json.insert("numberOfSongs", numberOfSongs);
  json.insert("teamSize", solo ? 1 : teamSize);
  json.insert("gameMode", QString::fromLatin1(solo ? SoloMode : MultiplayerMode));
  json.insert("scoreType", scoreType);
  json.insert("answeringMode", answeringMode);
  json.insert("lives", lives);

  QJsonObject modifiers = json.value("modifiers").toObject();
  modifiers.insert("skipGuessing", skipGuessing);
  modifiers.insert("skipReplay", skipReplay);
  modifiers.insert("queueing", queueing);
  modifiers.insert("duplicates", duplicates);
  modifiers.insert("rebroadcastSongs", rebroadcastSongs);
  modifiers.insert("dubSongs", dubSongs);
  modifiers.insert("fullSongRange", fullSongRange);
  modifiers.insert("quizJoin", quizJoin);
  json.insert("modifiers", modifiers);

  // The counts always add up to the number of songs; "standard" songs of the chosen kinds are drawn at random.
  json.insert("songType", QJsonObject{{"standardValue", QJsonObject{{"openings", openings}, {"endings", endings}, {"inserts", inserts}}},
                                      {"advancedValue", QJsonObject{{"openings", 0}, {"endings", 0}, {"inserts", 0}, {"random", numberOfSongs}}}});
  const bool allRandom = songSelection == RandomSelection;
  json.insert("songSelection", QJsonObject{{"standardValue", songSelection},
                                           {"advancedValue", QJsonObject{{"watched", allRandom ? 0 : numberOfSongs},
                                                                         {"unwatched", 0},
                                                                         {"random", allRandom ? numberOfSongs : 0}}}});
  QJsonObject guess = json.value("guessTime").toObject();
  guess.insert("randomOn", false);
  guess.insert("standardValue", guessSeconds);
  json.insert("guessTime", guess);

  QJsonObject difficultyJson = json.value("songDifficulity").toObject();
  QJsonObject levels;
  for (const QString &level : difficultyLevels())
    levels.insert(level, difficulty.contains(level));
  difficultyJson.insert("advancedOn", false);
  difficultyJson.insert("standardValue", levels);
  json.insert("songDifficulity", difficultyJson);
  return json;
}

QJsonObject HostSettings::changesFrom(const QJsonObject &current) const {
  const QJsonObject wanted = toJson();
  QJsonObject changes;
  for (auto it = wanted.begin(); it != wanted.end(); ++it) {
    if (it.key() == QLatin1String("password")) {
      if (isPrivate && !password.isEmpty())
        changes.insert(it.key(), it.value());
      continue;
    }
    if (current.contains(it.key()) && current.value(it.key()) != it.value())
      changes.insert(it.key(), it.value());
  }
  return changes;
}
