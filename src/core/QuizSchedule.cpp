#include "QuizSchedule.h"

#include <QJsonArray>
#include <QTimeZone>

namespace {

constexpr auto ServerTimeZone = "America/Chicago";
constexpr int FallbackOffsetSeconds = -6 * 3600;

QDate serverDate(const QDateTime &moment) {
  const QTimeZone zone{QByteArray(ServerTimeZone)};
  const QTimeZone usable = zone.isValid() ? zone : QTimeZone::fromSecondsAheadOfUtc(FallbackOffsetSeconds);
  return moment.toTimeZone(usable).date();
}

}  // namespace

QJsonObject QuizSchedule::requestFor(const QDateTime &now) {
  int year = 0;
  const int week = serverDate(now).weekNumber(&year);
  return {{"week", week}, {"year", year}};
}

void QuizSchedule::apply(const QJsonObject &reply) {
  m_year = reply.value("year").toInt();
  m_week = reply.value("week").toInt();
  m_themedDays.clear();
  for (const QJsonValue &quiz : reply.value("themedQuizzes").toArray())
    m_themedDays.insert(quiz.toObject().value("day").toInt());
}

QuizSchedule::Kind QuizSchedule::kindAt(const QDateTime &now) const {
  const QDate today = serverDate(now);
  int year = 0;
  const int week = today.weekNumber(&year);
  if (m_year == 0 || year != m_year || week != m_week)
    return Kind::Unknown;
  return m_themedDays.contains(today.dayOfWeek()) ? Kind::Themed : Kind::Ranked;
}
