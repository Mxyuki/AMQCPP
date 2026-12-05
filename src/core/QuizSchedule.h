#pragma once

#include <QDateTime>
#include <QJsonObject>
#include <QSet>

// AMQ's "Quiz of the Day" is a themed quiz on the days the schedule lists one, and the ranked game on the others. The
// schedule follows the server's calendar, which is Chicago time.
class QuizSchedule {
public:
  enum class Kind { Unknown, Ranked, Themed };

  // The request for the week that contains this moment.
  static QJsonObject requestFor(const QDateTime &now);

  void apply(const QJsonObject &reply);
  Kind kindAt(const QDateTime &now) const;

private:
  QSet<int> m_themedDays;
  int m_year = 0;
  int m_week = 0;
};
