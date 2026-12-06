#pragma once

#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <QDate>
#include <QDateTime>
#include <QJsonObject>
#include <QJsonValue>
#include <QVariantList>

#include <optional>

#include "QuizSchedule.h"
#include "Ranked.h"

// The daily game on the home page: ranked or themed today, whether it can be joined, the countdown to the next
// region's start with every region's time in the player's own zone, and the weekly calendar.
class RankedController : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(bool known READ known NOTIFY changed)
  Q_PROPERTY(QString title READ title NOTIFY changed)
  Q_PROPERTY(QString stateText READ stateText NOTIFY changed)
  Q_PROPERTY(bool joinable READ joinable NOTIFY changed)
  Q_PROPERTY(bool themed READ themed NOTIFY changed)
  Q_PROPERTY(bool live READ live NOTIFY changed)
  Q_PROPERTY(bool noviceOpen READ noviceOpen NOTIFY changed)
  Q_PROPERTY(bool expertOpen READ expertOpen NOTIFY changed)
  Q_PROPERTY(QString countdown READ countdown NOTIFY clockChanged)
  Q_PROPERTY(QString nextRegion READ nextRegion NOTIFY clockChanged)
  Q_PROPERTY(QVariantList series READ series NOTIFY clockChanged)
  Q_PROPERTY(QString weekLabel READ weekLabel NOTIFY scheduleChanged)
  Q_PROPERTY(QVariantList days READ days NOTIFY scheduleChanged)
  Q_PROPERTY(bool scheduleLoading READ scheduleLoading NOTIFY scheduleChanged)
  Q_PROPERTY(bool canGoBack READ canGoBack NOTIFY scheduleChanged)

public:
  explicit RankedController(QObject *parent = nullptr);

  bool known() const { return m_status.has_value(); }
  QString title() const;
  QString stateText() const;
  bool joinable() const { return m_status && m_status->joinable(); }
  bool themed() const { return m_status && m_status->themed(); }
  bool live() const { return m_status && m_status->live(); }
  bool noviceOpen() const { return m_status && m_status->noviceOpen; }
  bool expertOpen() const { return m_status && m_status->expertOpen; }
  QString countdown() const;
  QString nextRegion() const;
  QVariantList series() const;
  QString weekLabel() const;
  QVariantList days() const;
  bool scheduleLoading() const { return m_scheduleLoading; }
  bool canGoBack() const;
  QDateTime nextStart() const;

  // "novice" or "expert"; a themed quiz is always joined as expert.
  Q_INVOKABLE void join(const QString &mode);
  Q_INVOKABLE void showCurrentWeek();
  Q_INVOKABLE void showPreviousWeek();
  Q_INVOKABLE void showNextWeek();

  void handleCommand(const QString &name, const QJsonValue &data);
  void reset();

signals:
  void commandRequested(const QString &type, const QString &command, const QJsonObject &data);
  void joinRequested(Ranked::Mode mode, const QString &roomName);
  void changed();
  void clockChanged();
  void scheduleChanged();

private:
  void setStatus(const QJsonObject &json);
  void showWeek(const QDate &monday);
  QList<Ranked::Series> upcoming() const;

  std::optional<Ranked::Status> m_status;
  QuizSchedule m_schedule;
  QDate m_shownMonday;
  QTimer m_clock;
  bool m_scheduleLoading = false;
};
