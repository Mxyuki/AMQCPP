#pragma once

#include <QObject>
#include <QSoundEffect>
#include <QtQml/qqmlregistration.h>

#include <QJsonObject>
#include <QJsonValue>

#include <optional>

#include "ChatModel.h"
#include "Lobby.h"
#include "ParticipantModel.h"
#include "TeamPalette.h"

// The room we are in: players and teams, ready/start, the ready ping, and the room chat with its unread counter.
class LobbyController : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(bool active READ active NOTIFY changed)
  Q_PROPERTY(QString roomName READ roomName NOTIFY changed)
  Q_PROPERTY(QString hostName READ hostName NOTIFY changed)
  Q_PROPERTY(bool isHost READ isHost NOTIFY changed)
  Q_PROPERTY(bool isSpectator READ isSpectator NOTIFY changed)
  Q_PROPERTY(bool isReady READ isReady NOTIFY changed)
  Q_PROPERTY(bool started READ started NOTIFY changed)
  Q_PROPERTY(int playerCount READ playerCount NOTIFY changed)
  Q_PROPERTY(int capacity READ capacity NOTIFY changed)
  Q_PROPERTY(int readyCount READ readyCount NOTIFY changed)
  Q_PROPERTY(int waitingCount READ waitingCount NOTIFY changed)
  Q_PROPERTY(int spectatorCount READ spectatorCount NOTIFY changed)
  Q_PROPERTY(bool canStart READ canStart NOTIFY changed)
  Q_PROPERTY(int teamCount READ teamCount NOTIFY changed)
  Q_PROPERTY(int selfTeam READ selfTeam NOTIFY changed)
  Q_PROPERTY(QString selfTeamColor READ selfTeamColor NOTIFY changed)
  Q_PROPERTY(QStringList teamColors READ teamColors NOTIFY changed)
  Q_PROPERTY(bool teamChat READ teamChat WRITE setTeamChat NOTIFY changed)
  Q_PROPERTY(bool pinged READ pinged NOTIFY changed)
  Q_PROPERTY(bool communityMode READ communityMode NOTIFY changed)
  Q_PROPERTY(QString customQuizName READ customQuizName NOTIFY changed)
  Q_PROPERTY(ParticipantModel *players READ players CONSTANT)
  Q_PROPERTY(ParticipantModel *spectators READ spectators CONSTANT)
  Q_PROPERTY(ChatModel *chat READ chat CONSTANT)
  Q_PROPERTY(int unread READ unread NOTIFY unreadChanged)
  Q_PROPERTY(int unreadTeam READ unreadTeam NOTIFY unreadChanged)
  Q_PROPERTY(bool chatVisible READ chatVisible WRITE setChatVisible NOTIFY chatVisibleChanged)

public:
  explicit LobbyController(QObject *parent = nullptr);

  bool active() const { return m_lobby.has_value(); }
  QString roomName() const { return m_lobby ? m_lobby->roomName : QString(); }
  bool communityMode() const { return m_lobby && m_lobby->communityMode; }
  QString customQuizName() const { return m_lobby ? m_lobby->customQuizName : QString(); }
  QString hostName() const { return m_lobby ? m_lobby->hostName : QString(); }
  bool isHost() const { return m_lobby && m_lobby->isHost(); }
  bool isSpectator() const { return m_lobby && m_lobby->isSpectator(); }
  bool isReady() const { return m_lobby && m_lobby->isReady(); }
  bool started() const { return m_lobby && m_lobby->started; }
  int playerCount() const { return m_lobby ? static_cast<int>(m_lobby->players.size()) : 0; }
  int capacity() const { return m_lobby ? m_lobby->capacity : 0; }
  int readyCount() const { return m_lobby ? m_lobby->readyCount() : 0; }
  int waitingCount() const { return m_lobby ? m_lobby->waitingCount() : 0; }
  int spectatorCount() const { return m_lobby ? static_cast<int>(m_lobby->spectators.size()) : 0; }
  bool canStart() const { return isHost() && !started() && playerCount() > 0; }
  int teamCount() const { return m_lobby ? m_lobby->teamCount : 0; }
  int selfTeam() const { return m_lobby ? m_lobby->selfTeam() : 0; }
  QString selfTeamColor() const { return m_palette.colorFor(selfTeam()); }
  QStringList teamColors() const;
  bool teamChat() const { return m_teamChat; }
  void setTeamChat(bool on);
  bool pinged() const { return m_pinged; }
  ParticipantModel *players() { return &m_players; }
  ParticipantModel *spectators() { return &m_spectators; }
  ChatModel *chat() { return &m_chat; }
  int unread() const { return m_unread; }
  int unreadTeam() const { return m_unreadTeam; }
  bool chatVisible() const { return m_chatVisible; }
  void setChatVisible(bool visible);
  const TeamPalette &palette() const { return m_palette; }
  bool skipGuessing() const { return !m_lobby || m_lobby->skipGuessing; }
  bool skipReplay() const { return !m_lobby || m_lobby->skipReplay; }

  Q_INVOKABLE void toggleReady();
  Q_INVOKABLE void start();
  Q_INVOKABLE void leave();
  Q_INVOKABLE void watch();
  Q_INVOKABLE void play();
  Q_INVOKABLE void joinTeam(int team);
  Q_INVOKABLE void leaveTeam();
  Q_INVOKABLE void dismissPing();
  Q_INVOKABLE void sendChat(const QString &text);
  Q_INVOKABLE QVariantMap settingsForm() const;
  // Sends the changes to the room. Returns what is wrong with the new settings, or nothing.
  Q_INVOKABLE QVariantMap changeSettings(const QVariantMap &form);
  // Turns the room into a community quiz room playing that quiz (0 keeps the one picked).
  Q_INVOKABLE void useCommunityQuiz(int quizId);
  Q_INVOKABLE void kick(const QString &playerName);
  Q_INVOKABLE void promote(const QString &playerName);

  void setSelfName(const QString &name) { m_selfName = name; }
  void enter(const QJsonObject &response, const QString &fallbackName);
  void returnFromGame(const QJsonObject &lobbyInfo);
  void handleCommand(const QString &name, const QJsonValue &data);
  void reset();

signals:
  void commandRequested(const QString &type, const QString &command, const QJsonObject &data);
  void entered();
  void gameStarting(const QJsonObject &starting);
  void gameRunning(const QJsonObject &joined);
  void ended(const QString &notice);
  void changed();
  void unreadChanged();
  void settingsRequested(const QJsonObject &settings);
  void chatVisibleChanged();

private:
  void request(const QString &command, const QJsonObject &data = {});
  void refresh();
  void finish(const QString &notice);
  void addChatMessage(const QJsonObject &message);
  void addNotes(const QList<Lobby::Event> &events);
  void handlePing();
  void setUnread(int unread, int unreadTeam);

  std::optional<Lobby> m_lobby;
  ParticipantModel m_players;
  ParticipantModel m_spectators;
  ChatModel m_chat;
  TeamPalette m_palette;
  QSoundEffect m_pingSound;
  QString m_selfName;
  QString m_fallbackName;
  int m_unread = 0;
  int m_unreadTeam = 0;
  bool m_chatVisible = false;
  bool m_teamChat = true;
  bool m_pinged = false;
};
