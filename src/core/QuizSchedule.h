#pragma once

#include <QDate>
#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QString>

// AMQ's "Quiz of the Day" is a themed quiz on the days the schedule lists one, and the ranked game on the others. The
// schedule follows the server's calendar, which is Chicago time.
class QuizSchedule {
public:
  enum class Kind { Unknown, Ranked, Themed };

  struct Day {
    enum class Type { Ranked, Championship, RestDay, Themed };

    QDate date;
    Type type = Type::Ranked;
    QString name;
    QString description;
  };

  // The request for the week that contains this moment.
  static QJsonObject requestFor(const QDateTime &now);
  static QJsonObject requestFor(int week, int year);
  // The server's date at this moment.
  static QDate serverDate(const QDateTime &moment);
  // The ranked days around the monthly championship: the last Saturday of the month and the Sunday after.
  static Day::Type rankedTypeOf(const QDate &date);

  void apply(const QJsonObject &reply);
  bool isWeekOf(const QDateTime &moment) const;
  Kind kindAt(const QDateTime &now) const;
  int week() const { return m_week; }
  int year() const { return m_year; }
  const QList<Day> &days() const { return m_days; }

private:
  QList<Day> m_days;
  int m_year = 0;
  int m_week = 0;
};
