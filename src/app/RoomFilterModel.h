#pragma once

#include <QSortFilterProxyModel>
#include <QtQml/qqmlregistration.h>

// The rooms the page shows: searched, optionally without full or running rooms, friends' rooms first.
class RoomFilterModel : public QSortFilterProxyModel {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY filterChanged)
  Q_PROPERTY(bool hideFull READ hideFull WRITE setHideFull NOTIFY filterChanged)
  Q_PROPERTY(bool hidePlaying READ hidePlaying WRITE setHidePlaying NOTIFY filterChanged)
  Q_PROPERTY(bool hidePrivate READ hidePrivate WRITE setHidePrivate NOTIFY filterChanged)
  Q_PROPERTY(bool friendsOnly READ friendsOnly WRITE setFriendsOnly NOTIFY filterChanged)
  Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
  explicit RoomFilterModel(QAbstractItemModel *source, QObject *parent = nullptr);

  QString searchText() const { return m_searchText; }
  bool hideFull() const { return m_hideFull; }
  bool hidePlaying() const { return m_hidePlaying; }
  bool hidePrivate() const { return m_hidePrivate; }
  bool friendsOnly() const { return m_friendsOnly; }
  void setSearchText(const QString &text);
  void setHideFull(bool hide);
  void setHidePlaying(bool hide);
  void setHidePrivate(bool hide);
  void setFriendsOnly(bool only);

signals:
  void filterChanged();
  void countChanged();

protected:
  bool filterAcceptsRow(int row, const QModelIndex &parent) const override;
  bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;

private:
  // Changes one filter setting and filters the rooms again.
  template <typename Value>
  void changeFilter(Value &setting, const Value &value) {
    if (setting == value)
      return;
    beginFilterChange();
    setting = value;
    endFilterChange(Direction::Rows);
    emit filterChanged();
  }

  QString m_searchText;
  bool m_hideFull = false;
  bool m_hidePlaying = false;
  bool m_hidePrivate = false;
  bool m_friendsOnly = false;
};
