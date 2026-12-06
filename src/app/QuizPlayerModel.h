#pragma once

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

#include <QList>
#include <QSet>

#include "Quiz.h"
#include "TeamPalette.h"

// Everyone in the quiz, in a stable order, with their answer and score for the current round.
class QuizPlayerModel : public QAbstractListModel {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")

public:
  enum Role {
    NameRole = Qt::UserRole + 1,
    LevelRole,
    AvatarUrlRole,
    ScoreRole,
    AnsweredRole,
    AnswerShownRole,
    AnswerRole,
    ResultKnownRole,
    CorrectRole,
    SelfRole,
    InGameRole,
    TeamRole,
    TeamColorRole,
    GroupRole,
    LastAnswerRole,
    LastKnownRole,
    LastCorrectRole,
    FriendRole,
    UsedHintsRole,
    PlayerIdRole,
    PoseUrlRole,
    BackgroundUrlRole,
    SizeModifierRole
  };

  using QAbstractListModel::QAbstractListModel;

  int rowCount(const QModelIndex &parent = {}) const override;
  QVariant data(const QModelIndex &index, int role) const override;
  QHash<int, QByteArray> roleNames() const override;

  void setPlayers(const QList<Quiz::Player> &players, const QString &selfName, const TeamPalette &palette);
  void setFriends(const QSet<QString> &names);

private:
  bool sameLineup(const QList<Quiz::Player> &players) const;

  QList<Quiz::Player> m_players;
  QString m_selfName;
  QSet<QString> m_friends;
  TeamPalette m_palette;
};
