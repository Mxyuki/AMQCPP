#include "RoomFilterModel.h"

#include "RoomListModel.h"

RoomFilterModel::RoomFilterModel(QAbstractItemModel *source, QObject *parent) : QSortFilterProxyModel(parent) {
  setSourceModel(source);
  setDynamicSortFilter(true);
  sort(0, Qt::DescendingOrder);
  connect(this, &QAbstractItemModel::rowsInserted, this, &RoomFilterModel::countChanged);
  connect(this, &QAbstractItemModel::rowsRemoved, this, &RoomFilterModel::countChanged);
  connect(this, &QAbstractItemModel::modelReset, this, &RoomFilterModel::countChanged);
  connect(this, &QAbstractItemModel::layoutChanged, this, &RoomFilterModel::countChanged);
}

void RoomFilterModel::setSearchText(const QString &text) {
  if (m_searchText == text)
    return;
  m_searchText = text;
  refilter();
}

void RoomFilterModel::setHideFull(bool hide) {
  if (m_hideFull == hide)
    return;
  m_hideFull = hide;
  refilter();
}

void RoomFilterModel::setHidePlaying(bool hide) {
  if (m_hidePlaying == hide)
    return;
  m_hidePlaying = hide;
  refilter();
}

void RoomFilterModel::setHidePrivate(bool hide) {
  if (m_hidePrivate == hide)
    return;
  m_hidePrivate = hide;
  refilter();
}

void RoomFilterModel::setFriendsOnly(bool only) {
  if (m_friendsOnly == only)
    return;
  m_friendsOnly = only;
  refilter();
}

bool RoomFilterModel::filterAcceptsRow(int row, const QModelIndex &parent) const {
  const QModelIndex room = sourceModel()->index(row, 0, parent);
  const auto value = [&](int role) { return sourceModel()->data(room, role); };

  if (m_hideFull && value(RoomListModel::CapacityRole).toInt() <= value(RoomListModel::PlayerCountRole).toInt())
    return false;
  if (m_hidePlaying && !value(RoomListModel::InLobbyRole).toBool())
    return false;
  if (m_hidePrivate && value(RoomListModel::PrivateRole).toBool())
    return false;
  if (m_friendsOnly && value(RoomListModel::FriendCountRole).toInt() == 0)
    return false;

  const QStringList words = m_searchText.split(QLatin1Char(' '), Qt::SkipEmptyParts);
  const QString haystack = value(RoomListModel::NameRole).toString() + QLatin1Char(' ') +
                           value(RoomListModel::HostRole).toString() + QLatin1Char(' ') +
                           value(RoomListModel::PeopleRole).toString();
  for (const QString &word : words) {
    if (!haystack.contains(word, Qt::CaseInsensitive))
      return false;
  }
  return true;
}

bool RoomFilterModel::lessThan(const QModelIndex &left, const QModelIndex &right) const {
  const int leftFriends = left.data(RoomListModel::FriendCountRole).toInt();
  const int rightFriends = right.data(RoomListModel::FriendCountRole).toInt();
  if (leftFriends != rightFriends)
    return leftFriends < rightFriends;
  return left.data(RoomListModel::IdRole).toInt() < right.data(RoomListModel::IdRole).toInt();
}

void RoomFilterModel::refilter() {
  invalidateFilter();
  emit filterChanged();
}
