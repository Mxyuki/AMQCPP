#pragma once

#include <QSortFilterProxyModel>
#include <QtQml/qqmlregistration.h>

// A part of the quiz's players: one group of a big game, or only the player's friends.
class QuizPlayerFilter : public QSortFilterProxyModel {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
  explicit QuizPlayerFilter(QObject *parent = nullptr);

  int count() const { return rowCount(); }
  // 0 shows every group.
  void setGroup(int group);
  void setFriendsOnly(bool friendsOnly);

signals:
  void countChanged();

protected:
  bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
  int m_group = 0;
  bool m_friendsOnly = false;
};
