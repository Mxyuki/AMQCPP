#pragma once

#include <QAbstractListModel>
#include <QSet>
#include <QtQml/qqmlregistration.h>

#include <QHash>
#include <QJsonArray>
#include <QList>

#include "Friend.h"
#include "QuizSchedule.h"
#include "RoomListModel.h"

// The friend list. FriendFilterModel sorts and searches it for the panel.
class FriendListModel : public QAbstractListModel {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(int onlineCount READ onlineCount NOTIFY onlineCountChanged)

public:
  enum Role {
    NameRole = Qt::UserRole + 1,
    OnlineRole,
    PresenceRole,
    CanJoinRole,
    RoomIdRole,
    RoomNameRole,
    RoomPrivateRole,
    RoomOpenRole,
    AvatarUrlRole,
    ModeRole,
    UnreadRole,
    SortKeyRole
  };

  using QAbstractListModel::QAbstractListModel;

  int onlineCount() const;
  const Friend *find(const QString &name) const;
  QSet<QString> names() const;

  int rowCount(const QModelIndex &parent = {}) const override;
  QVariant data(const QModelIndex &index, int role) const override;
  QHash<int, QByteArray> roleNames() const override;

  void setFriends(const QJsonArray &friends);
  void add(const Friend &entry);
  void remove(const QString &name);
  void rename(const QString &oldName, const QString &newName);
  void setOnline(const QString &name, bool online);
  void setStatus(const QString &name, int socialStatus, const QJsonValue &gameState);
  void setAvatar(const QString &name, const QJsonObject &avatar);
  void updateRooms(const RoomListModel &rooms);
  void setDailyKind(QuizSchedule::Kind kind);
  void setUnread(const QString &name, int count);
  void clear();

signals:
  void onlineCountChanged();

private:
  int indexOf(const QString &name) const;
  void changed(int row);

  QList<Friend> m_friends;
  QHash<QString, int> m_unread;
  QuizSchedule::Kind m_dailyKind = QuizSchedule::Kind::Unknown;
};
