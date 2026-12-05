#include "CustomQuizController.h"

#include <QHash>
#include <QPointer>
#include <QRegularExpression>
#include <QUrlQuery>

#include <algorithm>

#include "AmqSession.h"

namespace {

constexpr auto QuizCreatorType = "quizCreator";
constexpr auto QuizList = "load custom quizzes";
constexpr auto PublicListId = "public quizzes list id";
constexpr auto PublicCategory = "public";
constexpr auto PublicListPath = "communityQuizPublicList";

const QHash<QString, QString> &loadCommands() {
  static const QHash<QString, QString> commands{{"official", "load official quizzes"},
                                                {"public", "get public quizzes list id"},
                                                {"favorites", "load favorite quizzes"},
                                                {"mine", "load player quizzes"},
                                                {"friends", "load friend quizzes"}};
  return commands;
}

}  // namespace

CustomQuizController::CustomQuizController(AmqSession *session, QObject *parent)
    : QObject(parent), m_session(session) {
  m_filter.setSourceModel(&m_model);
  m_filter.setFilterRole(CustomQuizListModel::SearchRole);
  m_filter.setFilterCaseSensitivity(Qt::CaseInsensitive);
}

void CustomQuizController::setSearchText(const QString &text) {
  if (m_searchText == text)
    return;
  m_searchText = text;
  m_filter.setFilterRegularExpression(QRegularExpression::escape(text.trimmed()));
  emit searchTextChanged();
}

void CustomQuizController::load(const QString &category) {
  const QString command = loadCommands().value(category);
  if (command.isEmpty())
    return;
  if (m_category != category) {
    m_category = category;
    emit categoryChanged();
  }
  m_model.setQuizzes({});
  setError({});
  setLoading(true);
  emit commandRequested(QString::fromLatin1(QuizCreatorType), command, {{"loadId", ++m_loadId}});
}

QVariantMap CustomQuizController::quiz(int quizId) const {
  const CustomQuiz *quiz = m_model.find(quizId);
  if (!quiz)
    return {};
  return {{"quizId", quiz->id},
          {"name", quiz->name},
          {"creator", quiz->creator},
          {"description", quiz->description},
          {"songCount", quiz->songCount}};
}

// Replies carry the load id they answer, so a slow reply for a category left behind is dropped.
void CustomQuizController::handleCommand(const QString &name, const QJsonValue &data) {
  const QJsonObject payload = data.toObject();
  const bool isQuizList = name == QLatin1String(QuizList);
  if (!isQuizList && name != QLatin1String(PublicListId))
    return;
  const int loadId = payload.value("loadId").toInt(-1);
  if (loadId != m_loadId)
    return;
  if (isQuizList)
    show(payload.value("quizzes").toArray(), false);
  else
    fetchPublicList(loadId, payload.value("customQuizListId").toVariant().toString());
}

void CustomQuizController::reset() {
  ++m_loadId;
  m_model.setQuizzes({});
  m_publicListId.clear();
  m_publicList = {};
  setLoading(false);
  setError({});
}

void CustomQuizController::show(const QJsonArray &quizzes, bool byLikes) {
  QList<CustomQuiz> list;
  list.reserve(quizzes.size());
  for (const QJsonValue &quiz : quizzes)
    list.append(CustomQuiz::fromJson(quiz.toObject()));
  if (byLikes)
    std::stable_sort(list.begin(), list.end(), [](const CustomQuiz &a, const CustomQuiz &b) {
      return a.likes > b.likes;
    });
  m_model.setQuizzes(std::move(list));
  setLoading(false);
}

void CustomQuizController::fetchPublicList(int loadId, const QString &listId) {
  if (!m_publicList.isEmpty() && listId == m_publicListId) {
    show(m_publicList, true);
    return;
  }
  const QPointer<CustomQuizController> alive(this);
  m_session->getJson(
      QString::fromLatin1(PublicListPath), QUrlQuery{{"masterId", listId}},
      [this, alive, loadId, listId](const QJsonDocument &document) {
        if (!alive)
          return;
        m_publicList = document.object().value("publicQuizzes").toArray();
        m_publicListId = listId;
        if (loadId == m_loadId && m_category == QLatin1String(PublicCategory))
          show(m_publicList, true);
      },
      [this, alive, loadId](const QString &) {
        if (!alive || loadId != m_loadId)
          return;
        setLoading(false);
        setError(tr("Couldn't load the quizzes."));
      });
}

void CustomQuizController::setLoading(bool loading) {
  if (m_loading == loading)
    return;
  m_loading = loading;
  emit loadingChanged();
}

void CustomQuizController::setError(const QString &error) {
  if (m_error == error)
    return;
  m_error = error;
  emit errorChanged();
}
