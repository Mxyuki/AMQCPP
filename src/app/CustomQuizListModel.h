#pragma once

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

#include <QList>

#include "CustomQuiz.h"

// The custom quizzes of the category the browser shows.
class CustomQuizListModel : public QAbstractListModel {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")

public:
  enum Role {
    IdRole = Qt::UserRole + 1,
    NameRole,
    CreatorRole,
    DescriptionRole,
    SongCountRole,
    LikesRole,
    PlaysRole,
    DifficultyRole,
    OpeningsRole,
    EndingsRole,
    InsertsRole,
    SearchRole
  };

  using QAbstractListModel::QAbstractListModel;

  int rowCount(const QModelIndex &parent = {}) const override;
  QVariant data(const QModelIndex &index, int role) const override;
  QHash<int, QByteArray> roleNames() const override;

  const CustomQuiz *find(int id) const;
  void setQuizzes(QList<CustomQuiz> quizzes);

private:
  QList<CustomQuiz> m_quizzes;
};
