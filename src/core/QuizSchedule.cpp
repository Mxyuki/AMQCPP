#include "QuizSchedule.h"

#include <QHash>
#include <QJsonArray>
#include <QTimeZone>

namespace {

constexpr auto ServerTimeZone = "America/Chicago";
constexpr int FallbackOffsetSeconds = -6 * 3600;
constexpr int DaysPerWeek = 7;
// January 4th is always in the first ISO week of its year.
constexpr int FirstWeekAnchorDay = 4;

QDate mondayOf(int week, int year) {
  const QDate anchor(year, 1, FirstWeekAnchorDay);
  return anchor.addDays(1 - anchor.dayOfWeek() + (week - 1) * DaysPerWeek);
}

}  // namespace

QDate QuizSchedule::serverDate(const QDateTime &moment) {
  const QTimeZone zone{QByteArray(ServerTimeZone)};
  const QTimeZone usable = zone.isValid() ? zone : QTimeZone::fromSecondsAheadOfUtc(FallbackOffsetSeconds);
  return moment.toTimeZone(usable).date();
}

QJsonObject QuizSchedule::requestFor(const QDateTime &now) {
  int year = 0;
  const int week = serverDate(now).weekNumber(&year);
  return requestFor(week, year);
}

QJsonObject QuizSchedule::requestFor(int week, int year) {
  return {{"week", week}, {"year", year}};
}

QuizSchedule::Day::Type QuizSchedule::rankedTypeOf(const QDate &date) {
  const QDate weekLater = date.addDays(DaysPerWeek);
  if (date.dayOfWeek() == Qt::Saturday && date.month() != weekLater.month())
    return Day::Type::Championship;
  if (date.dayOfWeek() == Qt::Sunday && date.addDays(-1).month() != weekLater.addDays(-1).month())
    return Day::Type::RestDay;
  return Day::Type::Ranked;
}

void QuizSchedule::apply(const QJsonObject &reply) {
  m_year = reply.value("year").toInt();
  m_week = reply.value("week").toInt();
  QHash<int, QJsonObject> themed;
  for (const QJsonValue &quiz : reply.value("themedQuizzes").toArray())
    themed.insert(quiz.toObject().value("day").toInt(), quiz.toObject());

  m_days.clear();
  const QDate monday = mondayOf(m_week, m_year);
  for (int weekday = Qt::Monday; weekday <= Qt::Sunday; ++weekday) {
    Day day;
    day.date = monday.addDays(weekday - Qt::Monday);
    if (themed.contains(weekday)) {
      day.type = Day::Type::Themed;
      day.name = themed.value(weekday).value("name").toString();
      day.description = themed.value(weekday).value("description").toString();
    } else {
      day.type = rankedTypeOf(day.date);
    }
    m_days.append(day);
  }
}

bool QuizSchedule::isWeekOf(const QDateTime &moment) const {
  int year = 0;
  const int week = serverDate(moment).weekNumber(&year);
  return m_year != 0 && year == m_year && week == m_week;
}

QuizSchedule::Kind QuizSchedule::kindAt(const QDateTime &now) const {
  if (!isWeekOf(now))
    return Kind::Unknown;
  const Day &today = m_days.at(serverDate(now).dayOfWeek() - Qt::Monday);
  return today.type == Day::Type::Themed ? Kind::Themed : Kind::Ranked;
}
