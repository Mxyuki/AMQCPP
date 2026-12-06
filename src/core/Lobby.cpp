#include "Lobby.h"

#include <QJsonArray>

namespace {

constexpr auto NewPlayer = "New Player";
constexpr auto PlayerLeft = "Player Left";
constexpr auto BecamePlayerMessage = "Spectator Change To Player";
constexpr auto ReadyChange = "Player Ready Change";
constexpr auto BecameSpectatorMessage = "Player Changed To Spectator";
constexpr auto AvatarChange = "avatar change";
constexpr auto PlayerRenamed = "player name change";
constexpr auto NewSpectator = "New Spectator";
constexpr auto SpectatorLeft = "Spectator Left";
constexpr auto SpectatorRenamed = "spectator name change";
constexpr auto HostPromotion = "Host Promotion";
constexpr auto SettingsChanged = "Room Settings Changed";
constexpr auto CustomQuizSelected = "custom quiz selected";
constexpr auto GameStarting = "Game Starting";
constexpr auto GameClosed = "game closed";
constexpr auto KickedFromGame = "Kicked From Game";
constexpr auto JoinTeam = "join team";
constexpr auto ReadyPing = "ready ping";
constexpr auto UpdateThemedTeam = "Update Themed Team";
constexpr auto LeaveThemedTeam = "Leave Themed Team";
constexpr auto KickedReason = "kicked";

Lobby::Participant participantOf(const QJsonObject &json) {
  return {json.value("gamePlayerId").toInt(-1), json.value("name").toString(), json.value("level").toInt(),
          json.value("ready").toBool(), json.value("teamNumber").toInt(0),
          Avatar::fromJson((json.contains("avatar") ? json.value("avatar") : json.value("avatarInfo"))
                               .toObject()
                               .value("avatar")
                               .toObject())};
}

template <typename Predicate>
void removeFirst(QList<Lobby::Participant> &people, Predicate matches) {
  for (qsizetype i = 0; i < people.size(); ++i) {
    if (matches(people.at(i))) {
      people.removeAt(i);
      return;
    }
  }
}

Lobby::Result updated(QList<Lobby::Event> events = {}) {
  return {Lobby::Outcome::Updated, std::move(events), {}};
}

}  // namespace

Lobby Lobby::fromJson(const QJsonObject &info, const QString &selfName) {
  Lobby lobby;
  lobby.selfName = selfName;
  lobby.gameId = info.value("gameId").toInt();
  lobby.hostName = info.value("hostName").toString();
  lobby.isSolo = info.value("soloMode").toBool();
  lobby.teamCount = info.value("numberOfTeams").toInt();
  lobby.started =
      (info.contains("inLobby") && !info.value("inLobby").toBool()) || info.value("quizState").isObject();
  lobby.closeTime = QDateTime::fromString(info.value("roomCloseTime").toString(), Qt::ISODateWithMs);
  lobby.communityMode = info.value("communityMode").toBool();
  lobby.customQuizName = info.value("customQuizDescription").toObject().value("name").toString();
  lobby.applySettings(info.value("settings").toObject());
  const QJsonValue running = info.value("quizState").toObject().value("players");
  for (const QJsonValue &player : (info.contains("players") ? info.value("players") : running).toArray())
    lobby.addPlayer(player.toObject());
  for (const QJsonValue &spectator : info.value("spectators").toArray())
    lobby.addSpectator(spectator.toObject());
  return lobby;
}

bool Lobby::isReady() const {
  const Participant *self = findPlayer(selfName);
  return self && self->ready;
}

int Lobby::selfTeam() const {
  const Participant *self = findPlayer(selfName);
  return self ? self->team : 0;
}

int Lobby::waitingCount() const {
  int count = 0;
  for (const Participant &player : players)
    count += !player.ready && player.name != hostName ? 1 : 0;
  return count;
}

int Lobby::readyCount() const {
  int count = 0;
  for (const Participant &player : players)
    count += player.ready ? 1 : 0;
  return count;
}

const Lobby::Participant *Lobby::findPlayer(const QString &name) const {
  for (const Participant &player : players) {
    if (player.name == name)
      return &player;
  }
  return nullptr;
}

const Lobby::Participant *Lobby::findSpectator(const QString &name) const {
  for (const Participant &spectator : spectators) {
    if (spectator.name == name)
      return &spectator;
  }
  return nullptr;
}

Lobby::Result Lobby::apply(const QString &message, const QJsonObject &data) {
  if (message == QLatin1String(GameClosed))
    return {Outcome::Ended, {}, data.value("reason").toString()};
  if (message == QLatin1String(KickedFromGame))
    return {Outcome::Ended, {{Event::Kind::Kicked, selfName}}, QString::fromLatin1(KickedReason)};
  if (message == QLatin1String(GameStarting)) {
    started = true;
    return {Outcome::Started, {}, {}};
  }
  if (message == QLatin1String(ReadyPing))
    return {Outcome::Pinged, {}, {}};
  if (message == QLatin1String(JoinTeam)) {
    applyTeam(data);
    return updated();
  }
  if (message == QLatin1String(UpdateThemedTeam)) {
    applyThemedTeam(data.value("description").toObject());
    return updated();
  }
  if (message == QLatin1String(LeaveThemedTeam)) {
    themedTeam.reset();
    return updated();
  }
  if (message == QLatin1String(CustomQuizSelected)) {
    customQuizName = data.value("quizDescription").toObject().value("name").toString();
    return updated();
  }
  if (message == QLatin1String(SettingsChanged)) {
    applySettings(data.value("changes").toObject());
    communityMode = data.value("communityMode").toBool(communityMode);
    if (!communityMode)
      customQuizName.clear();
    // Any change of the rules asks everyone to confirm again.
    for (Participant &player : players)
      player.ready = false;
    return updated();
  }
  if (message == QLatin1String(HostPromotion)) {
    hostName = data.value("newHost").toString();
    return updated({{Event::Kind::NewHost, hostName}});
  }
  const Result playerResult = applyPlayerEvent(message, data);
  return playerResult.outcome != Outcome::Ignored ? playerResult : applySpectatorEvent(message, data);
}

Lobby::Participant *Lobby::playerById(int id) {
  for (Participant &player : players) {
    if (player.id == id)
      return &player;
  }
  return nullptr;
}

Lobby::Result Lobby::applyPlayerEvent(const QString &message, const QJsonObject &data) {
  if (message == QLatin1String(NewPlayer)) {
    addPlayer(data);
    return updated({{Event::Kind::Joined, data.value("name").toString()}});
  }
  if (message == QLatin1String(BecamePlayerMessage)) {
    removeSpectator(data.value("name").toString());
    addPlayer(data);
    return updated({{Event::Kind::BecamePlayer, data.value("name").toString()}});
  }
  if (message == QLatin1String(PlayerLeft)) {
    const QString name = data.value("player").toObject().value("name").toString();
    removePlayer(name);
    if (data.contains("newHost"))
      hostName = data.value("newHost").toString();
    return updated({{data.value("kicked").toBool() ? Event::Kind::Kicked : Event::Kind::Left, name}});
  }
  if (message == QLatin1String(ReadyChange)) {
    if (Participant *player = playerById(data.value("gamePlayerId").toInt(-1)))
      player->ready = data.value("ready").toBool();
    return updated();
  }
  if (message == QLatin1String(BecameSpectatorMessage)) {
    const QString name = data.value("playerDescription").toObject().value("name").toString();
    removePlayer(name);
    addSpectator(data.value("spectatorDescription").toObject());
    return updated({{Event::Kind::BecameSpectator, name}});
  }
  if (message == QLatin1String(AvatarChange)) {
    if (Participant *player = playerById(data.value("gamePlayerId").toInt(-1)))
      player->avatar = Avatar::fromJson(data.value("avatar").toObject().value("avatar").toObject());
    return updated();
  }
  if (message == QLatin1String(PlayerRenamed)) {
    if (Participant *player = playerById(data.value("gamePlayerId").toInt(-1)))
      player->name = data.value("newName").toString();
    if (data.value("isHost").toBool())
      hostName = data.value("newName").toString();
    return updated();
  }
  return {};
}

Lobby::Result Lobby::applySpectatorEvent(const QString &message, const QJsonObject &data) {
  if (message == QLatin1String(NewSpectator)) {
    addSpectator(data);
    return updated({{Event::Kind::StartedWatching, data.value("name").toString()}});
  }
  if (message == QLatin1String(SpectatorLeft)) {
    const QString name = data.value("spectator").toString();
    removeSpectator(name);
    if (data.contains("newHost"))
      hostName = data.value("newHost").toString();
    return updated({{data.value("kicked").toBool() ? Event::Kind::Kicked : Event::Kind::StoppedWatching, name}});
  }
  if (message == QLatin1String(SpectatorRenamed)) {
    const QString oldName = data.value("name").toString();
    for (Participant &spectator : spectators) {
      if (spectator.name == oldName)
        spectator.name = data.value("newName").toString();
    }
    if (data.value("isHost").toBool())
      hostName = data.value("newName").toString();
    return updated();
  }
  return {};
}

void Lobby::addPlayer(const QJsonObject &json) {
  removePlayer(json.value("name").toString());
  players.append(participantOf(json));
}

void Lobby::addSpectator(const QJsonObject &json) {
  removeSpectator(json.value("name").toString());
  spectators.append(participantOf(json));
}

bool Lobby::removePlayer(const QString &name) {
  const qsizetype before = players.size();
  removeFirst(players, [&](const Participant &player) { return player.name == name; });
  return players.size() != before;
}

bool Lobby::removeSpectator(const QString &name) {
  const qsizetype before = spectators.size();
  removeFirst(spectators, [&](const Participant &spectator) { return spectator.name == name; });
  return spectators.size() != before;
}

void Lobby::applyTeam(const QJsonObject &data) {
  if (Participant *player = playerById(data.value("gamePlayerId").toInt(-1))) {
    player->team = data.value("newTeam").toInt(0);
    if (player->team == 0)
      player->ready = false;
  }
}

void Lobby::applyThemedTeam(const QJsonObject &description) {
  ThemedTeam team;
  team.code = description.value("teamCode").toString();
  team.hostName = description.value("hostName").toString();
  team.maxSize = description.value("maxTeamSize").toInt();
  team.isPublic = description.value("public").toBool();
  for (const QJsonValue &member : description.value("players").toArray())
    team.members.append(member.toObject().value("name").toString());
  themedTeam = team;
}

void Lobby::applySettings(const QJsonObject &changes) {
  for (auto it = changes.begin(); it != changes.end(); ++it)
    settings.insert(it.key(), it.value());
  if (changes.contains("numberOfTeams"))
    teamCount = changes.value("numberOfTeams").toInt();
  if (changes.contains("modifiers")) {
    const QJsonObject modifiers = changes.value("modifiers").toObject();
    skipGuessing = modifiers.value("skipGuessing").toBool(skipGuessing);
    skipReplay = modifiers.value("skipReplay").toBool(skipReplay);
    quizJoin = modifiers.value("quizJoin").toBool(quizJoin);
  }
  if (changes.contains("roomName"))
    roomName = changes.value("roomName").toString();
  if (changes.contains("gameMode"))
    gameMode = changes.value("gameMode").toString();
  if (changes.contains("roomSize"))
    capacity = changes.value("roomSize").toInt();
}
