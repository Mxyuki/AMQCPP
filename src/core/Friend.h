#pragma once

#include <QJsonObject>
#include <QJsonValue>
#include <QString>

#include "Avatar.h"
#include "Room.h"

// One entry of the friend list: who they are, whether they are online and which game they are in.
struct Friend {
  enum class Presence { Offline, Online, Away, DoNotDisturb, InLobby, InQuiz, Spectating, InNexus };

  struct Game {
    int id = -1;
    bool isPrivate = false;
    bool inLobby = false;
    bool isSolo = false;
    bool isSpectator = false;
    bool inNexus = false;
    bool isQuizOfTheDay = false;
    bool isJam = false;
    bool inEvent = false;
  };

  QString name;
  bool online = false;
  Avatar avatar;
  Game game;
  bool inGame = false;
  int roomId = -1;
  QString roomName;
  bool roomIsPrivate = false;
  bool roomIsOpen = false;

  static Friend fromJson(const QJsonObject &json);
  static QString presenceId(Presence presence);

  Presence presence() const;
  bool canJoin() const { return online && !game.isQuizOfTheDay && targetRoomId() >= 0; }
  int targetRoomId() const;

  void setOnline(bool isOnline);
  void setStatus(int socialStatus, const QJsonValue &gameState);
  void setAvatar(const QJsonObject &json) { avatar = Avatar::fromJson(json); }
  bool setRoom(const Room *room);

private:
  int m_socialStatus = 0;
};
