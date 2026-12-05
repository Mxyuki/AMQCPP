#include "FriendFilterModel.h"

#include <QRegularExpression>

#include "FriendListModel.h"

FriendFilterModel::FriendFilterModel(QAbstractItemModel *source, QObject *parent) : QSortFilterProxyModel(parent) {
  setSourceModel(source);
  setDynamicSortFilter(true);
  setFilterRole(FriendListModel::NameRole);
  setFilterCaseSensitivity(Qt::CaseInsensitive);
  setSortRole(FriendListModel::SortKeyRole);
  sort(0);
}

void FriendFilterModel::setSearchText(const QString &text) {
  if (m_searchText == text)
    return;
  m_searchText = text;
  setFilterRegularExpression(QRegularExpression::escape(text));
  emit searchTextChanged();
}
