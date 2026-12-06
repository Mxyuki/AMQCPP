#include "RankedController.h"

#include <QLocale>
#include <QVariantMap>

#include <algorithm>

namespace {

constexpr auto RoomBrowserType = "roombrowser";
constexpr auto LoginMessage = "login complete";
constexpr auto StateChange = "ranked game state change";
constexpr auto ScheduleReply = "load quiz of the day schedule";
constexpr auto NoviceMode = "novice";
constexpr int ClockIntervalMs = 1000;
constexpr int DaysPerWeek = 7;
constexpr int SecondsPerMinute = 60;
constexpr int SecondsPerHour = 3600;
// AMQ keeps no schedule before the first week of 2025.
constexpr int FirstScheduledYear = 2025;
constexpr int FirstScheduledWeek = 1;

QString regionName(Ranked::Region region) {
  switch (region) {
    case Ranked::Region::West: return RankedController::tr("West");
    case Ranked::Region::East: return RankedController::tr("East");
    case Ranked::Region::Central:
    default: return RankedController::tr("Central");
  }
}

QString dayTypeKey(QuizSchedule::Day::Type type) {
  switch (type) {
    case QuizSchedule::Day::Type::Championship: return QStringLiteral("championship");
    case QuizSchedule::Day::Type::RestDay: return QStringLiteral("rest");
    case QuizSchedule::Day::Type::Themed: return QStringLiteral("themed");
    case QuizSchedule::Day::Type::Ranked:
    default: return QStringLiteral("ranked");
  }
}

QString dayTitle(const QuizSchedule::Day &day) {
  switch (day.type) {
    case QuizSchedule::Day::Type::Championship: return RankedController::tr("Championship");
    case QuizSchedule::Day::Type::RestDay: return RankedController::tr("Rest day");
    case QuizSchedule::Day::Type::Themed: return day.name;
    case QuizSchedule::Day::Type::Ranked:
    default: return RankedController::tr("Ranked");
  }
}

QString dayNote(const QuizSchedule::Day &day) {
  switch (day.type) {
    case QuizSchedule::Day::Type::Championship: return RankedController::tr("Top 150 of the month.");
    case QuizSchedule::Day::Type::RestDay: return RankedController::tr("No quiz.");
    case QuizSchedule::Day::Type::Themed: return day.description;
    case QuizSchedule::Day::Type::Ranked:
    default: return {};
  }
}

QDate mondayOf(const QDate &date) {
  return date.addDays(Qt::Monday - date.dayOfWeek());
}

QString clockText(qint64 seconds) {
  const qint64 hours = seconds / SecondsPerHour;
  const qint64 minutes = seconds % SecondsPerHour / SecondsPerMinute;
  return QStringLiteral("%1:%2:%3")
      .arg(hours)
      .arg(minutes, 2, 10, QLatin1Char('0'))
      .arg(seconds % SecondsPerMinute, 2, 10, QLatin1Char('0'));
}

}  // namespace

RankedController::RankedController(QObject *parent) : QObject(parent) {
  m_clock.setInterval(ClockIntervalMs);
  connect(&m_clock, &QTimer::timeout, this, &RankedController::clockChanged);
}

QString RankedController::title() const {
  if (!m_status)
    return tr("Ranked");
  if (m_status->themed())
    return tr("Themed quiz");
  if (m_status->championship())
    return tr("Championship");
  return tr("Ranked");
}

QString RankedController::stateText() const {
  if (!m_status)
    return {};
  switch (m_status->state) {
    case Ranked::State::Lobby:
    case Ranked::State::ChampionshipLobby:
    case Ranked::State::ThemedLobby: return tr("Lobby open");
    case Ranked::State::Running:
    case Ranked::State::ChampionshipRunning:
    case Ranked::State::ThemedRunning: return tr("Playing");
    case Ranked::State::Finished:
    case Ranked::State::ChampionshipFinished:
    case Ranked::State::ThemedFinished: return tr("Finished");
    case Ranked::State::RestDay: return tr("Rest day");
    case Ranked::State::Offline:
    case Ranked::State::ChampionshipOffline:
    case Ranked::State::ThemedOffline:
    default: return tr("Closed");
  }
}

QList<Ranked::Series> RankedController::upcoming() const {
  const bool restDay = m_status && m_status->state == Ranked::State::RestDay;
  return Ranked::upcoming(QDateTime::currentDateTime(), restDay);
}

QDateTime RankedController::nextStart() const {
  return upcoming().constFirst().start;
}

// While a game plays, its region shows instead of a countdown.
QString RankedController::countdown() const {
  if (m_status && m_status->running())
    return {};
  const qint64 seconds = QDateTime::currentDateTime().secsTo(nextStart());
  return clockText(std::max<qint64>(0, seconds));
}

QString RankedController::nextRegion() const {
  if (m_status && m_status->running())
    return regionName(m_status->region);
  return regionName(upcoming().constFirst().region);
}

QVariantList RankedController::series() const {
  const QDate today = QDate::currentDate();
  const QLocale locale;
  const QList<Ranked::Series> starts = upcoming();
  QVariantList list;
  for (qsizetype i = 0; i < starts.size(); ++i) {
    const Ranked::Series &entry = starts.at(i);
    const QDateTime local = entry.start.toLocalTime();
    const QString day = local.date() == today ? tr("Today") : locale.dayName(local.date().dayOfWeek(),
                                                                             QLocale::ShortFormat);
    const bool playing = m_status && m_status->running() && m_status->region == entry.region;
    list.append(QVariantMap{{"name", regionName(entry.region)},
                            {"time", locale.toString(local.time(), QLocale::ShortFormat)},
                            {"day", day},
                            {"next", i == 0},
                            {"playing", playing}});
  }
  return list;
}

QString RankedController::weekLabel() const {
  if (!m_shownMonday.isValid())
    return {};
  const QDate thisMonday = mondayOf(QuizSchedule::serverDate(QDateTime::currentDateTime()));
  if (m_shownMonday == thisMonday)
    return tr("This week");
  const QLocale locale;
  const QString format = QStringLiteral("d MMM");
  return tr("%1 – %2").arg(locale.toString(m_shownMonday, format),
                          locale.toString(m_shownMonday.addDays(DaysPerWeek - 1), format));
}

QVariantList RankedController::days() const {
  if (m_scheduleLoading)
    return {};
  const QDate today = QuizSchedule::serverDate(QDateTime::currentDateTime());
  const QLocale locale;
  QVariantList list;
  for (const QuizSchedule::Day &day : m_schedule.days()) {
    list.append(QVariantMap{{"weekday", locale.dayName(day.date.dayOfWeek(), QLocale::ShortFormat)},
                            {"date", locale.toString(day.date, QStringLiteral("d MMM"))},
                            {"type", dayTypeKey(day.type)},
                            {"title", dayTitle(day)},
                            {"note", dayNote(day)},
                            {"today", day.date == today},
                            {"past", day.date < today}});
  }
  return list;
}

bool RankedController::canGoBack() const {
  int year = 0;
  const int week = m_shownMonday.weekNumber(&year);
  return m_shownMonday.isValid() && (year > FirstScheduledYear || week > FirstScheduledWeek);
}

void RankedController::join(const QString &mode) {
  if (!joinable())
    return;
  if (themed()) {
    emit joinRequested(Ranked::Mode::Expert, tr("Themed quiz"));
    return;
  }
  const bool novice = mode == QLatin1String(NoviceMode);
  if ((novice && !noviceOpen()) || (!novice && !expertOpen()))
    return;
  emit joinRequested(novice ? Ranked::Mode::Novice : Ranked::Mode::Expert,
                     novice ? tr("Ranked Novice") : tr("Ranked Expert"));
}

void RankedController::showCurrentWeek() {
  showWeek(mondayOf(QuizSchedule::serverDate(QDateTime::currentDateTime())));
}

void RankedController::showPreviousWeek() {
  if (canGoBack())
    showWeek(m_shownMonday.addDays(-DaysPerWeek));
}

void RankedController::showNextWeek() {
  if (m_shownMonday.isValid())
    showWeek(m_shownMonday.addDays(DaysPerWeek));
}

void RankedController::handleCommand(const QString &name, const QJsonValue &data) {
  if (name == QLatin1String(LoginMessage)) {
    setStatus(data.toObject().value("rankedState").toObject());
    m_clock.start();
  } else if (name == QLatin1String(StateChange)) {
    setStatus(data.toObject());
  } else if (name == QLatin1String(ScheduleReply)) {
    const QJsonObject reply = data.toObject();
    int year = 0;
    const int week = m_shownMonday.weekNumber(&year);
    if (reply.value("week").toInt() != week || reply.value("year").toInt() != year)
      return;
    m_schedule.apply(reply);
    m_scheduleLoading = false;
    emit scheduleChanged();
  }
}

void RankedController::reset() {
  m_clock.stop();
  m_status.reset();
  m_scheduleLoading = false;
  emit changed();
  emit clockChanged();
}

void RankedController::setStatus(const QJsonObject &json) {
  if (json.isEmpty())
    return;
  m_status = Ranked::Status::fromJson(json);
  emit changed();
  emit clockChanged();
}

void RankedController::showWeek(const QDate &monday) {
  m_shownMonday = monday;
  m_scheduleLoading = true;
  emit scheduleChanged();
  int year = 0;
  const int week = monday.weekNumber(&year);
  emit commandRequested(QString::fromLatin1(RoomBrowserType), QString::fromLatin1(ScheduleReply),
                        QuizSchedule::requestFor(week, year));
}
