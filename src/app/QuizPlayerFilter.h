#pragma once

#include <QSet>
#include <QSortFilterProxyModel>

#include <optional>
#include <QtQml/qqmlregistration.h>

// A part of the quiz's players: one group of a big game, one page of seats, or only the player's friends.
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
  // Only these players; nullopt shows them all.
  void setPlayerIds(const std::optional<QSet<int>> &ids);

signals:
  void countChanged();

protected:
  bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
  int m_group = 0;
  bool m_friendsOnly = false;
  std::optional<QSet<int>> m_playerIds;
};
