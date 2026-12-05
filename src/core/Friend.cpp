#include "Friend.h"

namespace {

constexpr int OnlineStatus = 1;
constexpr int DoNotDisturbStatus = 2;
constexpr int AwayStatus = 3;

}  // namespace

Friend Friend::fromJson(const QJsonObject &json) {
  Friend entry;
  entry.name = json.value("name").toString();
  entry.online = json.value("online").toBool();
  entry.avatar = Avatar::fromJson(json);
  entry.setStatus(json.value("status").toInt(), json.value("gameState"));
  return entry;
}

QString Friend::presenceId(Presence presence) {
  switch (presence) {
    case Presence::Online: return QStringLiteral("online");
    case Presence::Away: return QStringLiteral("away");
    case Presence::DoNotDisturb: return QStringLiteral("busy");
    case Presence::InLobby: return QStringLiteral("lobby");
    case Presence::InQuiz: return QStringLiteral("quiz");
    case Presence::Spectating: return QStringLiteral("spectating");
    case Presence::InNexus: return QStringLiteral("nexus");
    default: return QStringLiteral("offline");
  }
}

int Friend::targetRoomId() const {
  if (roomId >= 0)
    return roomId;
  return inGame && !game.inNexus && !game.isSolo ? game.id : -1;
}

Friend::Presence Friend::presence() const {
  if (!online)
    return Presence::Offline;
  if (inGame) {
    if (game.inNexus)
      return Presence::InNexus;
    if (game.inLobby)
      return Presence::InLobby;
    return game.isSpectator ? Presence::Spectating : Presence::InQuiz;
  }
  switch (m_socialStatus) {
    case DoNotDisturbStatus: return Presence::DoNotDisturb;
    case AwayStatus: return Presence::Away;
    default: return Presence::Online;
  }
}

void Friend::setOnline(bool isOnline) {
  online = isOnline;
  m_socialStatus = isOnline ? OnlineStatus : 0;
  inGame = false;
}

void Friend::setStatus(int socialStatus, const QJsonValue &gameState) {
  m_socialStatus = socialStatus;
  inGame = gameState.isObject();
  game = {};
  if (!inGame)
    return;
  const QJsonObject state = gameState.toObject();
  game.id = state.contains("gameId") ? state.value("gameId").toInt() : -1;
  game.isPrivate = state.value("private").toBool();
  game.inLobby = state.value("inLobby").toBool();
  game.isSolo = state.value("soloGame").toBool();
  game.isSpectator = state.value("isSpectator").toBool();
  game.inNexus = state.value("inNexusLobby").toBool();
  game.isQuizOfTheDay = state.value("isQuizOfTheDay").toBool();
  game.isJam = state.value("isJam").toBool();
  game.inEvent = state.value("inEventLobby").toBool();
}

bool Friend::setRoom(const Room *room) {
  const int newId = room ? room->id : -1;
  const bool newOpen = room && room->canJoin();
  if (newId == roomId && newOpen == roomIsOpen)
    return false;
  roomId = newId;
  roomName = room ? room->name : QString();
  roomIsPrivate = room && room->isPrivate;
  roomIsOpen = newOpen;
  return true;
}
