#include "HostSettings.h"

#include <QDate>
#include <QJsonArray>
#include <QJsonDocument>

#include <algorithm>
#include <cmath>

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
constexpr auto MixSelection = 2;
// AMQ's "mix" takes four songs in five from watched anime.
constexpr double MixWatchedShare = 0.8;
constexpr int DefaultLastYear = 2026;
// The complete settings travel with the form, so what it doesn't show (genres, hints…) survives a round trip.
constexpr auto BaseKey = "base";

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

HostSettings::Range rangeOf(const QJsonValue &value, HostSettings::Range fallback) {
  const QJsonArray pair = value.toArray();
  if (pair.size() != 2)
    return fallback;
  return {pair.at(0).toInt(fallback.from), pair.at(1).toInt(fallback.to)};
}

QJsonArray rangeToJson(HostSettings::Range range) {
  return {range.from, range.to};
}

HostSettings::Range ordered(HostSettings::Range range) {
  return {std::min(range.from, range.to), std::max(range.from, range.to)};
}

HostSettings::Period periodOf(const QJsonObject &json, const HostSettings::Period &fallback) {
  return {rangeOf(json.value("years"), fallback.years), rangeOf(json.value("seasons"), fallback.seasons)};
}

QJsonObject periodToJson(const HostSettings::Period &period) {
  return {{"years", rangeToJson(period.years)}, {"seasons", rangeToJson(period.seasons)}};
}

QVariantMap periodToVariant(const HostSettings::Period &period) {
  return {{"yearFrom", period.years.from},
          {"yearTo", period.years.to},
          {"seasonFrom", period.seasons.from},
          {"seasonTo", period.seasons.to}};
}

HostSettings::Period periodFromVariant(const QVariantMap &map) {
  return {ordered({map.value("yearFrom").toInt(), map.value("yearTo").toInt()}),
          {map.value("seasonFrom").toInt(), map.value("seasonTo").toInt()}};
}

QJsonObject withRandom(QJsonObject json, bool randomOn, int standardValue, HostSettings::Range range) {
  json.insert("randomOn", randomOn);
  json.insert("standardValue", standardValue);
  json.insert("randomValue", rangeToJson(range));
  return json;
}

}  // namespace

int HostSettings::lastYear() {
  return std::max(DefaultLastYear, QDate::currentDate().year());
}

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
  // A solo room reports one seat, which the server refuses when hosting.
  result.roomSize = std::clamp(s.value("roomSize").toInt(8), MinPlayers, MaxPlayers);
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
  result.readAdvanced(s);
  return result;
}

// A part counts as advanced when its numbers differ from what the basic form would give.
void HostSettings::readAdvanced(const QJsonObject &settings) {
  const QJsonObject selection = settings.value("songSelection").toObject().value("advancedValue").toObject();
  const QJsonObject types = settings.value("songType").toObject().value("advancedValue").toObject();
  const QJsonObject difficultyJson = settings.value("songDifficulity").toObject();
  const QJsonObject popularity = settings.value("songPopularity").toObject();
  const QJsonObject guess = settings.value("guessTime").toObject();
  const QJsonObject sample = settings.value("samplePoint").toObject();
  const QJsonObject vintageJson = settings.value("vintage").toObject();
  const QJsonObject animeTypes = settings.value("type").toObject();

  followBasicForm();
  const auto count = [](const QJsonObject &json, const char *key, int fallback) {
    return json.value(QLatin1String(key)).toInt(fallback);
  };
  const int watched = count(selection, "watched", watchedCount);
  const int unwatched = count(selection, "unwatched", unwatchedCount);
  const int randomWatched = count(selection, "random", randomWatchedCount);
  selectionAdvanced = watched != watchedCount || unwatched != unwatchedCount || randomWatched != randomWatchedCount;
  watchedCount = watched;
  unwatchedCount = unwatched;
  randomWatchedCount = randomWatched;

  const int openingsWanted = count(types, "openings", openingCount);
  const int endingsWanted = count(types, "endings", endingCount);
  const int insertsWanted = count(types, "inserts", insertCount);
  const int randomTypes = count(types, "random", randomTypeCount);
  typesAdvanced = openingsWanted != openingCount || endingsWanted != endingCount || insertsWanted != insertCount ||
                  randomTypes != randomTypeCount;
  openingCount = openingsWanted;
  endingCount = endingsWanted;
  insertCount = insertsWanted;
  randomTypeCount = randomTypes;

  difficultyAdvanced = difficultyJson.value("advancedOn").toBool();
  difficultyRange = rangeOf(difficultyJson.value("advancedValue"), difficultyRange);
  if (popularity.value("advancedOn").toBool())
    popularityRange = rangeOf(popularity.value("advancedValue"), popularityRange);
  guessRandom = guess.value("randomOn").toBool();
  guessRange = rangeOf(guess.value("randomValue"), guessRange);
  samplePointRandom = sample.value("randomOn").toBool(samplePointRandom);
  samplePoint = sample.value("standardValue").toInt(samplePoint);
  sampleRange = rangeOf(sample.value("randomValue"), sampleRange);
  vintage = periodOf(vintageJson.value("standardValue").toObject(), vintage);
  for (const QJsonValue &period : vintageJson.value("advancedValueList").toArray())
    periods.append(periodOf(period.toObject(), vintage));
  animeScore = rangeOf(settings.value("animeScore").toObject().value("standardValue"), animeScore);
  playerScore = rangeOf(settings.value("playerScore").toObject().value("standardValue"), playerScore);
  tv = animeTypes.value("tv").toBool(true);
  movie = animeTypes.value("movie").toBool(true);
  ova = animeTypes.value("ova").toBool(true);
  ona = animeTypes.value("ona").toBool(true);
  special = animeTypes.value("special").toBool(true);
}

// What the basic form means in numbers, for every part that isn't advanced.
void HostSettings::followBasicForm() {
  if (!selectionAdvanced) {
    const bool mix = songSelection == MixSelection;
    const bool allRandom = songSelection == RandomSelection;
    const int mixWatched = static_cast<int>(std::ceil(numberOfSongs * MixWatchedShare));
    watchedCount = allRandom ? 0 : (mix ? mixWatched : numberOfSongs);
    unwatchedCount = mix ? numberOfSongs - watchedCount : 0;
    randomWatchedCount = allRandom ? numberOfSongs : 0;
  }
  if (!typesAdvanced) {
    openingCount = 0;
    endingCount = 0;
    insertCount = 0;
    randomTypeCount = numberOfSongs;
  }
}

HostSettings HostSettings::fromVariant(const QVariantMap &form, const HostSettings &base) {
  const QVariant carried = form.value(QLatin1String(BaseKey));
  HostSettings result = carried.isValid() ? fromJson(QJsonObject::fromVariantMap(carried.toMap())) : base;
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

  const auto range = [&](const char *fromKey, const char *toKey, Range &target) {
    number(fromKey, target.from);
    number(toKey, target.to);
    target = ordered(target);
  };
  flag("selectionAdvanced", result.selectionAdvanced);
  number("watchedCount", result.watchedCount);
  number("unwatchedCount", result.unwatchedCount);
  number("randomWatchedCount", result.randomWatchedCount);
  flag("typesAdvanced", result.typesAdvanced);
  number("openingCount", result.openingCount);
  number("endingCount", result.endingCount);
  number("insertCount", result.insertCount);
  number("randomTypeCount", result.randomTypeCount);
  flag("difficultyAdvanced", result.difficultyAdvanced);
  range("difficultyFrom", "difficultyTo", result.difficultyRange);
  range("popularityFrom", "popularityTo", result.popularityRange);
  flag("guessRandom", result.guessRandom);
  range("guessFrom", "guessTo", result.guessRange);
  number("samplePoint", result.samplePoint);
  flag("samplePointRandom", result.samplePointRandom);
  range("sampleFrom", "sampleTo", result.sampleRange);
  range("yearFrom", "yearTo", result.vintage.years);
  number("seasonFrom", result.vintage.seasons.from);
  number("seasonTo", result.vintage.seasons.to);
  if (form.contains(QLatin1String("periods"))) {
    result.periods.clear();
    for (const QVariant &period : form.value(QLatin1String("periods")).toList())
      result.periods.append(periodFromVariant(period.toMap()));
  }
  range("animeScoreFrom", "animeScoreTo", result.animeScore);
  range("playerScoreFrom", "playerScoreTo", result.playerScore);
  flag("tv", result.tv);
  flag("movie", result.movie);
  flag("ova", result.ova);
  flag("ona", result.ona);
  flag("special", result.special);
  result.followBasicForm();
  return result;
}

QVariantMap HostSettings::toVariant() const {
  return {{BaseKey, m_base.toVariantMap()},
          {"roomName", roomName},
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
          {"quizJoin", quizJoin},
          {"selectionAdvanced", selectionAdvanced},
          {"watchedCount", watchedCount},
          {"unwatchedCount", unwatchedCount},
          {"randomWatchedCount", randomWatchedCount},
          {"typesAdvanced", typesAdvanced},
          {"openingCount", openingCount},
          {"endingCount", endingCount},
          {"insertCount", insertCount},
          {"randomTypeCount", randomTypeCount},
          {"difficultyAdvanced", difficultyAdvanced},
          {"difficultyFrom", difficultyRange.from},
          {"difficultyTo", difficultyRange.to},
          {"popularityFrom", popularityRange.from},
          {"popularityTo", popularityRange.to},
          {"guessRandom", guessRandom},
          {"guessFrom", guessRange.from},
          {"guessTo", guessRange.to},
          {"samplePoint", samplePoint},
          {"samplePointRandom", samplePointRandom},
          {"sampleFrom", sampleRange.from},
          {"sampleTo", sampleRange.to},
          {"yearFrom", vintage.years.from},
          {"yearTo", vintage.years.to},
          {"seasonFrom", vintage.seasons.from},
          {"seasonTo", vintage.seasons.to},
          {"periods", periodsToVariant()},
          {"firstYear", FirstYear},
          {"lastYear", lastYear()},
          {"animeScoreFrom", animeScore.from},
          {"animeScoreTo", animeScore.to},
          {"playerScoreFrom", playerScore.from},
          {"playerScoreTo", playerScore.to},
          {"tv", tv},
          {"movie", movie},
          {"ova", ova},
          {"ona", ona},
          {"special", special}};
}

QVariantList HostSettings::periodsToVariant() const {
  QVariantList list;
  for (const Period &period : periods)
    list.append(periodToVariant(period));
  return list;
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
  if (difficulty.isEmpty() && !difficultyAdvanced)
    errors.insert("difficulty", QObject::tr("Pick at least one difficulty."));
  if (selectionAdvanced && watchedCount + unwatchedCount + randomWatchedCount != numberOfSongs)
    errors.insert("selectionCounts", QObject::tr("Must add up to %n song(s).", "", numberOfSongs));
  if (typesAdvanced && openingCount + endingCount + insertCount + randomTypeCount != numberOfSongs)
    errors.insert("typeCounts", QObject::tr("Must add up to %n song(s).", "", numberOfSongs));
  if (!tv && !movie && !ova && !ona && !special)
    errors.insert("animeTypes", QObject::tr("Pick at least one type."));
  return errors;
}

QJsonObject HostSettings::toJson() const {
  QJsonObject json = m_base;
  json.insert("roomName", solo ? QString::fromLatin1(SoloRoomName) : roomName);
  json.insert("privateRoom", isPrivate && !solo);
  json.insert("password", password);
  json.insert("roomSize", std::clamp(roomSize, MinPlayers, MaxPlayers));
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

  writeAdvanced(json);
  return json;
}

void HostSettings::writeAdvanced(QJsonObject &json) const {
  // Counts of a type left unticked go to the random share, which draws only from the ticked types.
  const int openingsWanted = openings ? openingCount : 0;
  const int endingsWanted = endings ? endingCount : 0;
  const int insertsWanted = inserts ? insertCount : 0;
  const int randomTypes = numberOfSongs - openingsWanted - endingsWanted - insertsWanted;
  json.insert("songType",
              QJsonObject{{"standardValue", QJsonObject{{"openings", openings}, {"endings", endings},
                                                        {"inserts", inserts}}},
                          {"advancedValue", QJsonObject{{"openings", openingsWanted}, {"endings", endingsWanted},
                                                        {"inserts", insertsWanted}, {"random", randomTypes}}}});
  json.insert("songSelection",
              QJsonObject{{"standardValue", songSelection},
                          {"advancedValue", QJsonObject{{"watched", watchedCount}, {"unwatched", unwatchedCount},
                                                        {"random", randomWatchedCount}}}});
  json.insert("guessTime", withRandom(json.value("guessTime").toObject(), guessRandom, guessSeconds, guessRange));
  json.insert("samplePoint",
              withRandom(json.value("samplePoint").toObject(), samplePointRandom, samplePoint, sampleRange));

  QJsonObject levels;
  for (const QString &level : difficultyLevels())
    levels.insert(level, difficulty.contains(level));
  QJsonObject difficultyJson = json.value("songDifficulity").toObject();
  difficultyJson.insert("advancedOn", difficultyAdvanced);
  difficultyJson.insert("standardValue", levels);
  difficultyJson.insert("advancedValue", rangeToJson(difficultyRange));
  json.insert("songDifficulity", difficultyJson);

  QJsonObject popularity = json.value("songPopularity").toObject();
  popularity.insert("advancedOn", popularityRange != Range{0, MaxPercent});
  popularity.insert("advancedValue", rangeToJson(popularityRange));
  json.insert("songPopularity", popularity);

  QJsonArray periodList;
  for (const Period &period : periods)
    periodList.append(periodToJson(period));
  json.insert("vintage", QJsonObject{{"standardValue", periodToJson(vintage)}, {"advancedValueList", periodList}});

  QJsonObject animeScoreJson = json.value("animeScore").toObject();
  animeScoreJson.insert("standardValue", rangeToJson(animeScore));
  json.insert("animeScore", animeScoreJson);
  QJsonObject playerScoreJson = json.value("playerScore").toObject();
  playerScoreJson.insert("standardValue", rangeToJson(playerScore));
  json.insert("playerScore", playerScoreJson);
  json.insert("type",
              QJsonObject{{"tv", tv}, {"movie", movie}, {"ova", ova}, {"ona", ona}, {"special", special}});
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
    if (solo && it.key() == QLatin1String("roomSize"))
      continue;
    if (current.contains(it.key()) && current.value(it.key()) != it.value())
      changes.insert(it.key(), it.value());
  }
  return changes;
}
