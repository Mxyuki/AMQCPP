#include "CustomQuizListModel.h"

namespace {

QString difficultyName(CustomQuiz::Difficulty level) {
  switch (level) {
    case CustomQuiz::Difficulty::Easy: return QStringLiteral("easy");
    case CustomQuiz::Difficulty::Medium: return QStringLiteral("medium");
    case CustomQuiz::Difficulty::Hard: return QStringLiteral("hard");
  }
  return {};
}

}  // namespace

int CustomQuizListModel::rowCount(const QModelIndex &parent) const {
  return parent.isValid() ? 0 : int(m_quizzes.size());
}

QVariant CustomQuizListModel::data(const QModelIndex &index, int role) const {
  if (!checkIndex(index, CheckIndexOption::IndexIsValid))
    return {};
  const CustomQuiz &quiz = m_quizzes.at(index.row());
  switch (role) {
    case IdRole: return quiz.id;
    case NameRole: return quiz.name;
    case CreatorRole: return quiz.creator;
    case DescriptionRole: return quiz.description;
    case SongCountRole: return quiz.songCount;
    case LikesRole: return quiz.likes;
    case PlaysRole: return quiz.plays;
    case DifficultyRole: return difficultyName(quiz.difficultyLevel());
    case OpeningsRole: return quiz.openings;
    case EndingsRole: return quiz.endings;
    case InsertsRole: return quiz.inserts;
    case SearchRole: return quiz.name + QLatin1Char(' ') + quiz.creator;
    default: return {};
  }
}

QHash<int, QByteArray> CustomQuizListModel::roleNames() const {
  return {{IdRole, "quizId"},
          {NameRole, "name"},
          {CreatorRole, "creator"},
          {DescriptionRole, "description"},
          {SongCountRole, "songCount"},
          {LikesRole, "likes"},
          {PlaysRole, "plays"},
          {DifficultyRole, "difficulty"},
          {OpeningsRole, "openings"},
          {EndingsRole, "endings"},
          {InsertsRole, "inserts"}};
}

const CustomQuiz *CustomQuizListModel::find(int id) const {
  for (const CustomQuiz &quiz : m_quizzes) {
    if (quiz.id == id)
      return &quiz;
  }
  return nullptr;
}

void CustomQuizListModel::setQuizzes(QList<CustomQuiz> quizzes) {
  beginResetModel();
  m_quizzes = std::move(quizzes);
  endResetModel();
}
