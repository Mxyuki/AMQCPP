#pragma once

#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <QJsonObject>
#include <QJsonValue>

#include <optional>

#include "Ranked.h"
#include "RoomFilterModel.h"
#include "RoomListModel.h"

// The room browser: the live room list (tracked from sign-in on, so friends can be located), joining or spectating a room, and the room we are currently in.
class RoomBrowser : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(RoomFilterModel *list READ list CONSTANT)
  Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
  Q_PROPERTY(bool joining READ joining NOTIFY joiningChanged)
  Q_PROPERTY(QString error READ error NOTIFY errorChanged)
  Q_PROPERTY(bool inRoom READ inRoom NOTIFY currentRoomChanged)
  Q_PROPERTY(QString currentRoomName READ currentRoomName NOTIFY currentRoomChanged)

public:
  explicit RoomBrowser(QObject *parent = nullptr);

  RoomFilterModel *list() { return &m_filter; }
  RoomListModel *model() { return &m_rooms; }
  bool loading() const { return !m_listed; }
  bool joining() const { return m_pending.has_value(); }
  QString error() const { return m_error; }
  bool inRoom() const { return m_current.has_value(); }
  QString currentRoomName() const { return m_current ? m_current->name : QString(); }

  Q_INVOKABLE void join(int roomId, const QString &password = {});
  Q_INVOKABLE void spectate(int roomId, const QString &password = {}, bool fromInvite = false);
  // Joins today's ranked game or themed quiz: its lobby, or the game itself once it plays.
  void joinRanked(Ranked::Mode mode, const QString &roomName);
  Q_INVOKABLE void dismissError();
  // Opens a room with these settings. Returns what is wrong with them, or nothing when the request was sent.
  Q_INVOKABLE QVariantMap host(const QVariantMap &form);
  // The form as it will be sent: the advanced parts that follow the basic form get its numbers.
  Q_INVOKABLE QVariantMap settled(const QVariantMap &form) const;
  // Opens a room playing a custom quiz, named after the quiz when solo. Same return as host().
  Q_INVOKABLE QVariantMap hostCustomQuiz(const QVariantMap &form, const QString &quizName);
  Q_INVOKABLE QVariantList describe(int roomId) const;

  void handleCommand(const QString &name, const QJsonValue &data);
  void forgetRoom(const QString &notice);
  // Ends a join or host that is waiting for the server with this reason. False when nothing was waiting.
  bool failJoining(const QString &reason);
  void reset();

signals:
  void commandRequested(const QString &type, const QString &command, const QJsonObject &data);
  void joined(const QJsonObject &lobbyInfo, const QString &roomName);
  void hostRequested(const QJsonObject &settings);
  void loadingChanged();
  void joiningChanged();
  void errorChanged();
  void currentRoomChanged();

private:
  struct PendingJoin {
    int roomId = 0;
    bool spectating = false;
    bool hosting = false;
    QString fallbackName;
  };
  struct CurrentRoom {
    QString name;
  };

  void request(const QString &command, const QJsonObject &data = {});
  void handleRooms(const QJsonObject &data);
  void handleJoinResponse(const QJsonObject &response);
  void giveUpJoining();
  void setError(const QString &error);
  void setPending(const std::optional<PendingJoin> &pending);
  void setCurrent(const std::optional<CurrentRoom> &current);

  RoomListModel m_rooms;
  RoomFilterModel m_filter;
  QTimer m_joinTimeout;
  std::optional<PendingJoin> m_pending;
  std::optional<CurrentRoom> m_current;
  QString m_error;
  bool m_listed = false;
};
