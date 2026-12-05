#pragma once

#include <QSortFilterProxyModel>
#include <QtQml/qqmlregistration.h>

// The friends the panel shows: sorted online first, optionally narrowed by a search.
class FriendFilterModel : public QSortFilterProxyModel {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)

public:
  explicit FriendFilterModel(QAbstractItemModel *source, QObject *parent = nullptr);

  QString searchText() const { return m_searchText; }
  void setSearchText(const QString &text);

signals:
  void searchTextChanged();

private:
  QString m_searchText;
};
