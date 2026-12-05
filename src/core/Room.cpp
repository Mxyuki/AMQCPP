#include "Room.h"

#include <QJsonArray>
#include <QJsonValue>

namespace {

constexpr int HintScore = 2;
constexpr int SpeedScore = 3;
constexpr int LivesScore = 4;
constexpr int BossScore = 5;
constexpr int LootingSelection = 2;

constexpr auto CommunityMode = "Community";
constexpr auto ThemedMode = "Themed";
constexpr auto EventMode = "event-hosted";

QString guessTimeText(const QJsonObject &guessTime) {
  if (!guessTime.value("randomOn").toBool())
    return QString::number(guessTime.value("standardValue").toInt());
  const QJsonArray range = guessTime.value("randomValue").toArray();
  return QStringLiteral("%1-%2").arg(range.at(0).toInt()).arg(range.at(1).toInt());
}

QStringList namesOf(const QJsonValue &people) {
  QStringList names;
  for (const QJsonValue &person : people.toArray())
    names.append(person.toObject().value("name").toString());
  return names;
}

QStringList stringsOf(const QJsonValue &values) {
  QStringList strings;
  for (const QJsonValue &value : values.toArray())
    strings.append(value.toString());
  return strings;
}

// The server sends the same message to add and to remove someone: if they are listed they left, otherwise joined.
void toggleName(QStringList &names, const QString &name) {
  if (name.isEmpty())
    return;
  if (!names.removeOne(name))
    names.append(name);
}

void trackFriend(QStringList &friends, const QString &friendName, bool joined) {
  if (friendName.isEmpty())
    return;
  if (joined)
    friends.append(friendName);
  else
    friends.removeOne(friendName);
}

Room::Mode modeOf(const QString &gameMode, int scoreType, int showSelection) {
  if (gameMode == CommunityMode || gameMode == ThemedMode)
    return Room::Mode::Community;
  if (showSelection == LootingSelection)
    return Room::Mode::BattleRoyale;
  if (gameMode == EventMode)
    return Room::Mode::Awards;
  switch (scoreType) {
    case HintScore: return Room::Mode::Hint;
    case LivesScore: return Room::Mode::LastManStanding;
    case SpeedScore: return Room::Mode::QuickDraw;
    case BossScore: return Room::Mode::BossFight;
    default: return Room::Mode::Standard;
  }
}

}  // namespace

Room Room::fromJson(const QJsonObject &json) {
  Room room;
  room.id = json.value("id").toInt();
  room.host = json.value("host").toString();
  room.hostAvatar = Avatar::fromJson(json.value("hostAvatar").toObject().value("avatar").toObject());
  room.inLobby = json.value("inLobby").toBool(true);
  room.playerCount = json.value("numberOfPlayers").toInt();
  room.spectatorCount = json.value("numberOfSpectators").toInt();
  room.songsLeft = json.value("songLeft").toInt();
  room.friends = stringsOf(json.value("friendNames"));

  const QJsonObject everyone = json.value("allPlayers").toObject();
  room.players = namesOf(everyone.value("players"));
  room.spectators = namesOf(everyone.value("spectators"));
  room.applySettings(json.value("settings").toObject());
  return room;
}

QString Room::modeId(Mode mode) {
  switch (mode) {
    case Mode::Community: return QStringLiteral("community");
    case Mode::BattleRoyale: return QStringLiteral("royale");
    case Mode::Hint: return QStringLiteral("hint");
    case Mode::LastManStanding: return QStringLiteral("lives");
    case Mode::QuickDraw: return QStringLiteral("speed");
    case Mode::BossFight: return QStringLiteral("boss");
    case Mode::Awards: return QStringLiteral("awards");
    default: return QStringLiteral("standard");
  }
}

namespace {

bool kindSelected(const QJsonObject &songType, const char *key) {
  const bool enabled = songType.value("standardValue").toObject().value(QLatin1String(key)).toBool();
  const QJsonObject counts = songType.value("advancedValue").toObject();
  return enabled && (counts.value(QLatin1String(key)).toInt() > 0 || counts.value("random").toInt() > 0);
}

}  // namespace

Room::SongKinds Room::songKinds() const {
  const QJsonObject songType = settings.value("songType").toObject();
  if (mode == Mode::Community || songType.isEmpty())
    return {};
  return {kindSelected(songType, "openings"), kindSelected(songType, "endings"), kindSelected(songType, "inserts")};
}

Room::Difficulty Room::difficulty() const {
  const QJsonObject value = settings.value("songDifficulity").toObject();
  Difficulty result;
  if (value.value("advancedOn").toBool()) {
    const QJsonArray range = value.value("advancedValue").toArray();
    result.isRange = true;
    result.low = range.at(0).toInt();
    result.high = range.at(1).toInt(100);
    return result;
  }
  const QJsonObject levels = value.value("standardValue").toObject();
  for (const QString &level : {QStringLiteral("beginner"), QStringLiteral("easy"), QStringLiteral("medium"),
                               QStringLiteral("hard"), QStringLiteral("expert")}) {
    if (levels.value(level).toBool())
      result.levels.append(level);
  }
  result.allLevels = result.levels.size() == 5;
  return result;
}

void Room::applySettings(const QJsonObject &changes) {
  for (auto it = changes.begin(); it != changes.end(); ++it)
    settings.insert(it.key(), it.value());
  if (changes.contains("roomName"))
    name = changes.value("roomName").toString();
  if (changes.contains("roomSize"))
    capacity = changes.value("roomSize").toInt();
  if (changes.contains("numberOfSongs"))
    songCount = changes.value("numberOfSongs").toInt();
  if (changes.contains("privateRoom"))
    isPrivate = changes.value("privateRoom").toBool();
  if (changes.contains("guessTime"))
    guessTime = guessTimeText(changes.value("guessTime").toObject());
  if (changes.contains("teamSize"))
    teamSize = changes.value("teamSize").toInt(1);
  if (changes.contains("gameMode"))
    m_gameMode = changes.value("gameMode").toString();
  if (changes.contains("scoreType"))
    m_scoreType = changes.value("scoreType").toInt();
  if (changes.contains("showSelection"))
    m_showSelection = changes.value("showSelection").toInt();
  mode = modeOf(m_gameMode, m_scoreType, m_showSelection);
}

void Room::applyPlayerChange(const QJsonObject &payload) {
  const int newCount = payload.value("playerCount").toInt();
  trackFriend(friends, payload.value("friend").toString(), newCount > playerCount);
  playerCount = newCount;
  if (payload.contains("newHost"))
    host = payload.value("newHost").toObject().value("name").toString();
  toggleName(players, payload.value("playerName").toString());
}

void Room::applySpectatorChange(const QJsonObject &payload) {
  const int newCount = payload.value("spectatorCount").toInt();
  trackFriend(friends, payload.value("friend").toString(), newCount > spectatorCount);
  spectatorCount = newCount;
  toggleName(spectators, payload.value("playerName").toString());
}

Room::ChangeResult Room::applyChange(const QJsonObject &payload) {
  const QString type = payload.value("changeType").toString();
  if (type == QLatin1String("settings")) {
    applySettings(payload.value("change").toObject());
  } else if (type == QLatin1String("players")) {
    applyPlayerChange(payload);
  } else if (type == QLatin1String("spectators")) {
    applySpectatorChange(payload);
  } else if (type == QLatin1String("songsLeft")) {
    songsLeft = payload.value("songsLeft").toInt();
  } else if (type == QLatin1String("game start")) {
    inLobby = false;
    songsLeft = songCount;
  } else if (type == QLatin1String("game over")) {
    inLobby = true;
  } else {
    return ChangeResult::Removed;
  }
  return ChangeResult::Updated;
}
