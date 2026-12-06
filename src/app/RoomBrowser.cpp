#include "RoomBrowser.h"

#include <QJsonArray>

#include "CustomQuiz.h"
#include "HostSettings.h"
#include "RoomSettingsView.h"
#include "ServerStrings.h"

namespace {

constexpr auto RoomBrowserType = "roombrowser";
constexpr auto JoinResponse = "Join Game";
constexpr auto HostResponse = "Host Game";
constexpr auto QuizCreatorType = "quizCreator";
constexpr auto HostCustomResponse = "Host Custom Game";
constexpr auto SpectateResponse = "Spectate Game";
constexpr auto LoginMessage = "login complete";
constexpr auto RoomsMessage = "New Rooms";
constexpr auto RoomChangeMessage = "Room Change";
constexpr int JoinTimeoutMs = 8000;

QString joinErrorText(const QString &serverKey) {
  if (serverKey.contains(QLatin1String("wrong_password")))
    return QObject::tr("Wrong password.");
  if (serverKey.contains(QLatin1String("full")))
    return QObject::tr("This room is full.");
  return QObject::tr("Couldn't join.");
}

QString hostErrorText(const QString &serverKey) {
  if (serverKey.isEmpty())
    return QObject::tr("Couldn't open the room.");
  return QObject::tr("Couldn't open: %1").arg(serverStrings().translate(serverKey));
}

}  // namespace

RoomBrowser::RoomBrowser(QObject *parent) : QObject(parent), m_filter(&m_rooms) {
  m_joinTimeout.setSingleShot(true);
  m_joinTimeout.setInterval(JoinTimeoutMs);
  connect(&m_joinTimeout, &QTimer::timeout, this, &RoomBrowser::giveUpJoining);
}

void RoomBrowser::join(int roomId, const QString &password) {
  if (joining())
    return;
  setError({});
  setPending(PendingJoin{roomId, false});
  request(QStringLiteral("join game"), {{"gameId", roomId}, {"password", password}});
}

void RoomBrowser::spectate(int roomId, const QString &password, bool fromInvite) {
  if (joining())
    return;
  setError({});
  setPending(PendingJoin{roomId, true});
  QJsonObject data{{"gameId", roomId}, {"password", password}};
  if (fromInvite)
    data.insert("gameInvite", true);
  request(QStringLiteral("spectate game"), data);
}

void RoomBrowser::joinRanked(Ranked::Mode mode, const QString &roomName) {
  if (joining())
    return;
  setError({});
  setPending(PendingJoin{0, false, false, roomName});
  request(QStringLiteral("join ranked game"), Ranked::joinRequest(mode));
}

void RoomBrowser::forgetRoom(const QString &notice) {
  setCurrent(std::nullopt);
  setError(notice);
}

QVariantList RoomBrowser::describe(int roomId) const {
  const Room *room = m_rooms.find(roomId);
  return room ? RoomSettingsView::sections(*room) : QVariantList();
}

QVariantMap RoomBrowser::host(const QVariantMap &form) {
  if (joining())
    return {};
  const HostSettings settings = HostSettings::fromVariant(form, HostSettings::defaults());
  const QVariantMap errors = settings.validate();
  if (!errors.isEmpty())
    return errors;
  setError({});
  setPending(PendingJoin{0, false, true});
  request(settings.solo ? QStringLiteral("host solo room") : QStringLiteral("host room"),
          {{"settings", settings.toJson()}, {"communityMode", false}});
  emit hostRequested(settings.toJson());
  return {};
}

QVariantMap RoomBrowser::settled(const QVariantMap &form) const {
  return HostSettings::fromVariant(form, HostSettings::defaults()).toVariant();
}

QVariantMap RoomBrowser::hostCustomQuiz(const QVariantMap &form, const QString &quizName) {
  if (joining())
    return {};
  const CustomQuizRoom room = CustomQuizRoom::fromVariant(form);
  const QVariantMap errors = room.validate();
  if (!errors.isEmpty())
    return errors;
  setError({});
  setPending(PendingJoin{0, false, true, quizName});
  emit commandRequested(QString::fromLatin1(QuizCreatorType), QStringLiteral("host custom quiz"), room.toJson());
  return {};
}

void RoomBrowser::dismissError() {
  setError({});
}

void RoomBrowser::handleCommand(const QString &name, const QJsonValue &data) {
  if (name == QLatin1String(LoginMessage))
    request(QStringLiteral("get rooms"));
  else if (name == QLatin1String(RoomsMessage))
    handleRooms(data.toObject());
  else if (name == QLatin1String(RoomChangeMessage))
    m_rooms.applyChange(data.toObject().value("roomId").toInt(), data.toObject());
  else if (name == QLatin1String(JoinResponse) || name == QLatin1String(SpectateResponse) ||
           name == QLatin1String(HostResponse) || name == QLatin1String(HostCustomResponse))
    handleJoinResponse(data.toObject());
}

void RoomBrowser::reset() {
  m_listed = false;
  m_rooms.clear();
  setPending(std::nullopt);
  setCurrent(std::nullopt);
  setError({});
  emit loadingChanged();
}

void RoomBrowser::request(const QString &command, const QJsonObject &data) {
  emit commandRequested(QString::fromLatin1(RoomBrowserType), command, data);
}

void RoomBrowser::handleRooms(const QJsonObject &data) {
  for (const QJsonValue &room : data.value("standard").toArray())
    m_rooms.upsert(Room::fromJson(room.toObject()));
  if (m_listed)
    return;
  m_listed = true;
  emit loadingChanged();
}

void RoomBrowser::handleJoinResponse(const QJsonObject &response) {
  if (!m_pending)
    return;
  const PendingJoin joined = *m_pending;
  setPending(std::nullopt);

  if (response.value("error").toBool()) {
    const QString serverKey = response.value("errorMsg").toString();
    setError(joined.hosting ? hostErrorText(serverKey) : joinErrorText(serverKey));
    return;
  }
  const Room *room = joined.hosting ? nullptr : m_rooms.find(joined.roomId);
  QString name = room ? room->name : response.value("settings").toObject().value("roomName").toString();
  if (name.isEmpty())
    name = joined.fallbackName;
  setCurrent(CurrentRoom{name});
  emit this->joined(response, name);
}

bool RoomBrowser::failJoining(const QString &reason) {
  if (!m_pending)
    return false;
  setPending(std::nullopt);
  setError(reason);
  return true;
}

void RoomBrowser::giveUpJoining() {
  setPending(std::nullopt);
  setError(tr("No answer. Try again."));
}

void RoomBrowser::setError(const QString &error) {
  if (m_error == error)
    return;
  m_error = error;
  emit errorChanged();
}

void RoomBrowser::setPending(const std::optional<PendingJoin> &pending) {
  const bool changed = pending.has_value() != m_pending.has_value();
  m_pending = pending;
  if (pending)
    m_joinTimeout.start();
  else
    m_joinTimeout.stop();
  if (changed)
    emit joiningChanged();
}

void RoomBrowser::setCurrent(const std::optional<CurrentRoom> &current) {
  m_current = current;
  emit currentRoomChanged();
}
