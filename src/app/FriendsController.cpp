#include "FriendsController.h"

#include <QJsonArray>

namespace {

constexpr auto SocialType = "social";
// Room messages arrive in bursts; one lookup per burst is enough to keep every friend's room current.
constexpr int LocateDelayMs = 150;
// The day can change while the app stays open, and with it ranked or themed.
constexpr int DailyCheckMs = 10 * 60 * 1000;
constexpr auto ScheduleReply = "load quiz of the day schedule";

}  // namespace

FriendsController::FriendsController(RoomListModel *rooms, QObject *parent)
    : QObject(parent), m_rooms(rooms), m_filter(&m_friends) {
  m_locating.setSingleShot(true);
  m_locating.setInterval(LocateDelayMs);
  connect(&m_locating, &QTimer::timeout, this, [this] { m_friends.updateRooms(*m_rooms); });
  m_dailyClock.setInterval(DailyCheckMs);
  connect(&m_dailyClock, &QTimer::timeout, this, &FriendsController::refreshDailyKind);
  connect(rooms, &QAbstractItemModel::dataChanged, this, &FriendsController::scheduleLocating);
  connect(rooms, &QAbstractItemModel::rowsInserted, this, &FriendsController::scheduleLocating);
  connect(rooms, &QAbstractItemModel::rowsRemoved, this, &FriendsController::scheduleLocating);
  connect(rooms, &QAbstractItemModel::modelReset, this, &FriendsController::scheduleLocating);
  connect(&m_friends, &FriendListModel::onlineCountChanged, this, &FriendsController::onlineCountChanged);
  connect(&m_friends, &QAbstractItemModel::rowsInserted, this, &FriendsController::totalCountChanged);
  connect(&m_friends, &QAbstractItemModel::rowsRemoved, this, &FriendsController::totalCountChanged);
  connect(&m_friends, &QAbstractItemModel::modelReset, this, &FriendsController::totalCountChanged);
}

void FriendsController::invite(const QString &friendName) {
  emit commandRequested(QString::fromLatin1(SocialType), QStringLiteral("invite to game"),
                        {{"target", friendName}});
}

void FriendsController::dismissInvite(const QString &sender, int gameId) {
  for (int i = 0; i < m_invites.size(); ++i) {
    const QVariantMap invite = m_invites.at(i).toMap();
    if (invite.value("sender") == sender && invite.value("gameId") == gameId) {
      m_invites.removeAt(i);
      emit invitesChanged();
      return;
    }
  }
}

void FriendsController::handleCommand(const QString &name, const QJsonValue &data) {
  const QJsonObject payload = data.toObject();
  if (name == QLatin1String("login complete")) {
    m_friends.setFriends(payload.value("friends").toArray());
    scheduleLocating();
    emit commandRequested(QStringLiteral("roombrowser"), QString::fromLatin1(ScheduleReply),
                          QuizSchedule::requestFor(QDateTime::currentDateTime()));
    m_dailyClock.start();
  } else if (name == QLatin1String(ScheduleReply)) {
    // The calendar asks for other weeks too; only this week says what friends are playing today.
    QuizSchedule week;
    week.apply(payload);
    if (!week.isWeekOf(QDateTime::currentDateTime()))
      return;
    m_schedule = week;
    refreshDailyKind();
  } else if (name == QLatin1String("new friend"))
    m_friends.add(Friend::fromJson(payload));
  else if (name == QLatin1String("friend state change"))
    m_friends.setOnline(payload.value("name").toString(), payload.value("online").toBool());
  else if (name == QLatin1String("friend removed"))
    m_friends.remove(payload.value("name").toString());
  else if (name == QLatin1String("friend name change"))
    m_friends.rename(payload.value("oldName").toString(), payload.value("newName").toString());
  else if (name == QLatin1String("friend social status change"))
    m_friends.setStatus(payload.value("name").toString(), payload.value("socialStatus").toInt(),
                        payload.value("gameState"));
  else if (name == QLatin1String("friend profile image change"))
    m_friends.setAvatar(payload.value("name").toString(), payload.value("profileImage").toObject());
  else if (name == QLatin1String("game invite"))
    handleInvite(payload);
}

void FriendsController::reset() {
  m_dailyClock.stop();
  m_friends.clear();
  m_invites.clear();
  emit invitesChanged();
}

void FriendsController::refreshDailyKind() {
  m_friends.setDailyKind(m_schedule.kindAt(QDateTime::currentDateTime()));
}

void FriendsController::scheduleLocating() {
  m_locating.start();
}

void FriendsController::handleInvite(const QJsonObject &invite) {
  const QString sender = invite.value("sender").toString();
  const int gameId = invite.value("gameId").toInt();
  dismissInvite(sender, gameId);
  m_invites.append(QVariantMap{{"sender", sender}, {"gameId", gameId}});
  emit invitesChanged();
}
