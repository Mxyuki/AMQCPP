#include "FriendListModel.h"

namespace {

// Friends you can join come first, then the other online friends, then the offline ones; each group A to Z.
QString sortKey(const Friend &entry) {
  const QChar group = entry.canJoin() ? QLatin1Char('0') : (entry.online ? QLatin1Char('1') : QLatin1Char('2'));
  return group + entry.name.toLower();
}

QString modeOf(const Friend &entry, QuizSchedule::Kind dailyKind) {
  if (!entry.online || !entry.inGame)
    return {};
  if (entry.game.isQuizOfTheDay) {
    switch (dailyKind) {
      case QuizSchedule::Kind::Ranked: return QStringLiteral("ranked");
      case QuizSchedule::Kind::Themed: return QStringLiteral("themed");
      default: return QStringLiteral("daily");
    }
  }
  if (entry.game.isJam)
    return QStringLiteral("jam");
  if (entry.game.inEvent)
    return QStringLiteral("event");
  return entry.game.isPrivate ? QStringLiteral("private") : QString();
}

}  // namespace

int FriendListModel::onlineCount() const {
  int count = 0;
  for (const Friend &entry : m_friends)
    count += entry.online ? 1 : 0;
  return count;
}

const Friend *FriendListModel::find(const QString &name) const {
  const int row = indexOf(name);
  return row < 0 ? nullptr : &m_friends.at(row);
}

QSet<QString> FriendListModel::names() const {
  QSet<QString> names;
  for (const Friend &entry : m_friends)
    names.insert(entry.name);
  return names;
}

int FriendListModel::rowCount(const QModelIndex &parent) const {
  return parent.isValid() ? 0 : static_cast<int>(m_friends.size());
}

QVariant FriendListModel::data(const QModelIndex &index, int role) const {
  if (!index.isValid() || index.row() >= m_friends.size())
    return {};
  const Friend &entry = m_friends.at(index.row());
  switch (role) {
    case NameRole: return entry.name;
    case OnlineRole: return entry.online;
    case PresenceRole: return Friend::presenceId(entry.presence());
    case CanJoinRole: return entry.canJoin();
    case RoomIdRole: return entry.targetRoomId();
    case RoomNameRole: return entry.roomName;
    case RoomPrivateRole: return entry.roomId >= 0 ? entry.roomIsPrivate : entry.game.isPrivate;
    case RoomOpenRole: return entry.roomIsOpen;
    case AvatarUrlRole: return entry.avatar.headUrl();
    case ModeRole: return modeOf(entry, m_dailyKind);
    case UnreadRole: return m_unread.value(entry.name);
    case SortKeyRole: return sortKey(entry);
    default: return {};
  }
}

QHash<int, QByteArray> FriendListModel::roleNames() const {
  return {{NameRole, "name"},
          {OnlineRole, "online"},
          {PresenceRole, "presence"},
          {CanJoinRole, "canJoin"},
          {RoomIdRole, "roomId"},
          {RoomNameRole, "roomName"},
          {RoomPrivateRole, "roomIsPrivate"},
          {RoomOpenRole, "roomIsOpen"},
          {AvatarUrlRole, "avatarUrl"},
          {ModeRole, "mode"},
          {UnreadRole, "unread"},
          {SortKeyRole, "sortKey"}};
}

void FriendListModel::setFriends(const QJsonArray &friends) {
  beginResetModel();
  m_friends.clear();
  for (const QJsonValue &friendJson : friends)
    m_friends.append(Friend::fromJson(friendJson.toObject()));
  endResetModel();
  emit onlineCountChanged();
}

void FriendListModel::add(const Friend &entry) {
  if (indexOf(entry.name) >= 0)
    return;
  beginInsertRows({}, static_cast<int>(m_friends.size()), static_cast<int>(m_friends.size()));
  m_friends.append(entry);
  endInsertRows();
  emit onlineCountChanged();
}

void FriendListModel::remove(const QString &name) {
  const int row = indexOf(name);
  if (row < 0)
    return;
  beginRemoveRows({}, row, row);
  m_friends.removeAt(row);
  endRemoveRows();
  emit onlineCountChanged();
}

void FriendListModel::rename(const QString &oldName, const QString &newName) {
  const int row = indexOf(oldName);
  if (row < 0)
    return;
  m_friends[row].name = newName;
  changed(row);
}

void FriendListModel::setOnline(const QString &name, bool online) {
  const int row = indexOf(name);
  if (row < 0)
    return;
  m_friends[row].setOnline(online);
  changed(row);
  emit onlineCountChanged();
}

void FriendListModel::setStatus(const QString &name, int socialStatus, const QJsonValue &gameState) {
  const int row = indexOf(name);
  if (row < 0)
    return;
  m_friends[row].setStatus(socialStatus, gameState);
  changed(row);
}

void FriendListModel::setAvatar(const QString &name, const QJsonObject &avatar) {
  const int row = indexOf(name);
  if (row < 0)
    return;
  m_friends[row].setAvatar(avatar);
  changed(row);
}

void FriendListModel::updateRooms(const RoomListModel &rooms) {
  for (int row = 0; row < m_friends.size(); ++row) {
    if (m_friends[row].setRoom(rooms.locate(m_friends[row].name)))
      changed(row);
  }
}

void FriendListModel::setDailyKind(QuizSchedule::Kind kind) {
  if (m_dailyKind == kind)
    return;
  m_dailyKind = kind;
  if (!m_friends.isEmpty())
    emit dataChanged(index(0), index(static_cast<int>(m_friends.size()) - 1), {ModeRole});
}

void FriendListModel::setUnread(const QString &name, int count) {
  if (count > 0)
    m_unread.insert(name, count);
  else
    m_unread.remove(name);
  const int row = indexOf(name);
  if (row >= 0)
    emit dataChanged(index(row), index(row), {UnreadRole});
}

void FriendListModel::clear() {
  beginResetModel();
  m_friends.clear();
  m_unread.clear();
  endResetModel();
  emit onlineCountChanged();
}

int FriendListModel::indexOf(const QString &name) const {
  for (int row = 0; row < m_friends.size(); ++row) {
    if (m_friends.at(row).name == name)
      return row;
  }
  return -1;
}

void FriendListModel::changed(int row) {
  emit dataChanged(index(row), index(row));
}
