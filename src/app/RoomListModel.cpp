#include "RoomListModel.h"

#include "RoomSettingsView.h"

int RoomListModel::rowCount(const QModelIndex &parent) const {
  return parent.isValid() ? 0 : static_cast<int>(m_rooms.size());
}

QVariant RoomListModel::data(const QModelIndex &index, int role) const {
  if (!index.isValid() || index.row() >= m_rooms.size())
    return {};
  const Room &room = m_rooms.at(index.row());
  switch (role) {
    case IdRole: return room.id;
    case NameRole: return room.name;
    case HostRole: return room.host;
    case ModeRole: return Room::modeId(room.mode);
    case PlayerCountRole: return room.playerCount;
    case CapacityRole: return room.capacity;
    case SpectatorCountRole: return room.spectatorCount;
    case SongCountRole: return room.songCount;
    case SongsLeftRole: return room.songsLeft;
    case GuessTimeRole: return room.guessTime;
    case PrivateRole: return room.isPrivate;
    case InLobbyRole: return room.inLobby;
    case CanJoinRole: return room.canJoin();
    case FriendsRole: return room.friends.join(QStringLiteral(", "));
    case FriendCountRole: return static_cast<int>(room.friends.size());
    case PeopleRole: return (room.players + room.spectators).join(QLatin1Char(' '));
    case HostAvatarRole: return room.hostAvatar.headUrl();
    case KindsRole: return RoomSettingsView::songKindsText(room.songKinds());
    case DifficultyRole: return room.mode == Room::Mode::Community ? QString() : RoomSettingsView::difficultyText(room.difficulty());
    case TeamSizeRole: return room.teamSize;
    case MidGameJoinRole: return room.settings.value("modifiers").toObject().value("quizJoin").toBool();
    default: return {};
  }
}

QHash<int, QByteArray> RoomListModel::roleNames() const {
  return {{IdRole, "roomId"},
          {NameRole, "name"},
          {HostRole, "host"},
          {ModeRole, "mode"},
          {PlayerCountRole, "playerCount"},
          {CapacityRole, "capacity"},
          {SpectatorCountRole, "spectatorCount"},
          {SongCountRole, "songCount"},
          {SongsLeftRole, "songsLeft"},
          {GuessTimeRole, "guessTime"},
          {PrivateRole, "isPrivate"},
          {InLobbyRole, "inLobby"},
          {CanJoinRole, "canJoin"},
          {FriendsRole, "friends"},
          {FriendCountRole, "friendCount"},
          {PeopleRole, "people"},
          {HostAvatarRole, "hostAvatarUrl"},
          {KindsRole, "kinds"},
          {DifficultyRole, "difficulty"},
          {TeamSizeRole, "teamSize"},
          {MidGameJoinRole, "midGameJoin"}};
}

const Room *RoomListModel::find(int roomId) const {
  const int row = indexOf(roomId);
  return row < 0 ? nullptr : &m_rooms.at(row);
}

const Room *RoomListModel::locate(const QString &person) const {
  for (const Room &room : m_rooms) {
    if (room.hasPerson(person))
      return &room;
  }
  return nullptr;
}

void RoomListModel::upsert(const Room &room) {
  const int row = indexOf(room.id);
  if (row >= 0) {
    m_rooms[row] = room;
    emit dataChanged(index(row), index(row));
    return;
  }
  beginInsertRows({}, static_cast<int>(m_rooms.size()), static_cast<int>(m_rooms.size()));
  m_rooms.append(room);
  endInsertRows();
}

void RoomListModel::applyChange(int roomId, const QJsonObject &payload) {
  const int row = indexOf(roomId);
  if (row < 0)
    return;
  if (m_rooms[row].applyChange(payload) == Room::ChangeResult::Removed) {
    beginRemoveRows({}, row, row);
    m_rooms.removeAt(row);
    endRemoveRows();
    return;
  }
  emit dataChanged(index(row), index(row));
}

void RoomListModel::clear() {
  beginResetModel();
  m_rooms.clear();
  endResetModel();
}

int RoomListModel::indexOf(int roomId) const {
  for (int row = 0; row < m_rooms.size(); ++row) {
    if (m_rooms.at(row).id == roomId)
      return row;
  }
  return -1;
}
