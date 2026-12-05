#pragma once

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

#include <QList>

#include "Room.h"

// Every room the server told us about. The browser page shows it through RoomFilterModel.
class RoomListModel : public QAbstractListModel {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")

public:
  enum Role {
    IdRole = Qt::UserRole + 1,
    NameRole,
    HostRole,
    ModeRole,
    PlayerCountRole,
    CapacityRole,
    SpectatorCountRole,
    SongCountRole,
    SongsLeftRole,
    GuessTimeRole,
    PrivateRole,
    InLobbyRole,
    CanJoinRole,
    FriendsRole,
    FriendCountRole,
    PeopleRole,
    HostAvatarRole,
    KindsRole,
    DifficultyRole,
    TeamSizeRole,
    MidGameJoinRole
  };

  using QAbstractListModel::QAbstractListModel;

  int rowCount(const QModelIndex &parent = {}) const override;
  QVariant data(const QModelIndex &index, int role) const override;
  QHash<int, QByteArray> roleNames() const override;

  const Room *find(int roomId) const;
  const Room *locate(const QString &person) const;
  void upsert(const Room &room);
  void applyChange(int roomId, const QJsonObject &payload);
  void clear();

private:
  int indexOf(int roomId) const;

  QList<Room> m_rooms;
};
