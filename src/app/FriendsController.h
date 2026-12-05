#pragma once

#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <QJsonObject>
#include <QJsonValue>
#include <QVariantList>

#include "FriendFilterModel.h"
#include "FriendListModel.h"
#include "QuizSchedule.h"

// The friend list, available from every page, and the game invitations friends send us.
class FriendsController : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(FriendFilterModel *list READ list CONSTANT)
  Q_PROPERTY(int onlineCount READ onlineCount NOTIFY onlineCountChanged)
  Q_PROPERTY(int totalCount READ totalCount NOTIFY totalCountChanged)
  Q_PROPERTY(QVariantList invites READ invites NOTIFY invitesChanged)

public:
  explicit FriendsController(RoomListModel *rooms, QObject *parent = nullptr);

  FriendFilterModel *list() { return &m_filter; }
  FriendListModel *model() { return &m_friends; }
  int onlineCount() const { return m_friends.onlineCount(); }
  int totalCount() const { return m_friends.rowCount(); }
  QVariantList invites() const { return m_invites; }

  Q_INVOKABLE void invite(const QString &friendName);
  Q_INVOKABLE void dismissInvite(const QString &sender, int gameId);

  void handleCommand(const QString &name, const QJsonValue &data);
  void reset();

signals:
  void commandRequested(const QString &type, const QString &command, const QJsonObject &data);
  void onlineCountChanged();
  void totalCountChanged();
  void invitesChanged();

private:
  void handleInvite(const QJsonObject &invite);
  void scheduleLocating();
  void refreshDailyKind();

  RoomListModel *m_rooms;
  QTimer m_locating;
  QTimer m_dailyClock;
  QuizSchedule m_schedule;
  FriendListModel m_friends;
  FriendFilterModel m_filter;
  QVariantList m_invites;
};
