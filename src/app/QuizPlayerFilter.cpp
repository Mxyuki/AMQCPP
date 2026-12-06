#include "QuizPlayerFilter.h"

#include "QuizPlayerModel.h"

QuizPlayerFilter::QuizPlayerFilter(QObject *parent) : QSortFilterProxyModel(parent) {
  setDynamicSortFilter(true);
  connect(this, &QAbstractItemModel::rowsInserted, this, &QuizPlayerFilter::countChanged);
  connect(this, &QAbstractItemModel::rowsRemoved, this, &QuizPlayerFilter::countChanged);
  connect(this, &QAbstractItemModel::modelReset, this, &QuizPlayerFilter::countChanged);
  connect(this, &QAbstractItemModel::layoutChanged, this, &QuizPlayerFilter::countChanged);
}

void QuizPlayerFilter::setGroup(int group) {
  if (group == m_group)
    return;
  beginFilterChange();
  m_group = group;
  endFilterChange(Direction::Rows);
}

void QuizPlayerFilter::setFriendsOnly(bool friendsOnly) {
  if (friendsOnly == m_friendsOnly)
    return;
  beginFilterChange();
  m_friendsOnly = friendsOnly;
  endFilterChange(Direction::Rows);
}

void QuizPlayerFilter::setPlayerIds(const std::optional<QSet<int>> &ids) {
  if (ids == m_playerIds)
    return;
  beginFilterChange();
  m_playerIds = ids;
  endFilterChange(Direction::Rows);
}

bool QuizPlayerFilter::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const {
  const QModelIndex row = sourceModel()->index(sourceRow, 0, sourceParent);
  if (m_friendsOnly && !row.data(QuizPlayerModel::FriendRole).toBool())
    return false;
  if (m_playerIds && !m_playerIds->contains(row.data(QuizPlayerModel::PlayerIdRole).toInt()))
    return false;
  return m_group <= 0 || row.data(QuizPlayerModel::GroupRole).toInt() == m_group;
}
