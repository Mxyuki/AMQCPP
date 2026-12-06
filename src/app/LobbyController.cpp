#include "LobbyController.h"

#include <QJsonArray>
#include <QUrl>

#include "HostSettings.h"

namespace {

constexpr auto LobbyType = "lobby";
constexpr auto ChatMessage = "Game Chat Message";
constexpr auto ChatUpdate = "game chat update";
constexpr auto SystemMessage = "Game System Chat Message";
constexpr auto SettingsChanged = "Room Settings Changed";
constexpr auto PingSound = "qrc:/qt/qml/Amq/assets/notify.wav";
constexpr int MaxChatLength = 150;
constexpr int TeamCodeLength = 5;
constexpr qreal PingVolume = 0.8;

QString noteFor(const Lobby::Event &event) {
  switch (event.kind) {
    case Lobby::Event::Kind::Joined: return QObject::tr("%1 joined the room.").arg(event.name);
    case Lobby::Event::Kind::Left: return QObject::tr("%1 left the room.").arg(event.name);
    case Lobby::Event::Kind::Kicked: return QObject::tr("%1 was kicked from the room.").arg(event.name);
    case Lobby::Event::Kind::StartedWatching: return QObject::tr("%1 is watching.").arg(event.name);
    case Lobby::Event::Kind::StoppedWatching: return QObject::tr("%1 stopped watching.").arg(event.name);
    case Lobby::Event::Kind::BecamePlayer: return QObject::tr("%1 is now playing.").arg(event.name);
    case Lobby::Event::Kind::BecameSpectator: return QObject::tr("%1 is now watching.").arg(event.name);
    case Lobby::Event::Kind::NewHost: return QObject::tr("%1 is the new host.").arg(event.name);
  }
  return {};
}

QString endNotice(const QString &reason) {
  if (reason == QLatin1String("kicked"))
    return QObject::tr("You were kicked from the room.");
  return QObject::tr("The room was closed.");
}

}  // namespace

LobbyController::LobbyController(QObject *parent) : QObject(parent), m_palette(TeamPalette::random()) {
  m_pingSound.setSource(QUrl(QString::fromLatin1(PingSound)));
  m_pingSound.setVolume(PingVolume);
}

QStringList LobbyController::teamColors() const {
  QStringList colors;
  for (int team = 1; team <= teamCount(); ++team)
    colors.append(m_palette.colorFor(team));
  return colors;
}

void LobbyController::setTeamChat(bool on) {
  if (m_teamChat == on)
    return;
  m_teamChat = on;
  emit changed();
}

void LobbyController::setChatVisible(bool visible) {
  if (m_chatVisible == visible)
    return;
  m_chatVisible = visible;
  emit chatVisibleChanged();
  if (visible)
    setUnread(0, 0);
}

void LobbyController::toggleReady() {
  if (!m_lobby || isSpectator() || isHost())
    return;
  request(QStringLiteral("set ready"), {{"ready", !isReady()}});
}

void LobbyController::start() {
  if (canStart())
    request(QStringLiteral("start game"));
}

void LobbyController::leave() {
  request(QStringLiteral("leave game"));
  finish({});
}

void LobbyController::watch() {
  if (m_lobby && !isSpectator())
    request(QStringLiteral("change player to spectator"), {{"playerName", m_selfName}});
}

void LobbyController::play() {
  if (m_lobby && isSpectator())
    request(QStringLiteral("change to player"));
}

void LobbyController::joinTeam(int team) {
  if (m_lobby && !isSpectator() && team > 0)
    request(QStringLiteral("join team"), {{"teamNumber", team}});
}

void LobbyController::leaveTeam() {
  if (m_lobby && !isSpectator() && selfTeam() > 0)
    request(QStringLiteral("leave team"));
}

void LobbyController::dismissPing() {
  if (!m_pinged)
    return;
  m_pinged = false;
  emit changed();
}

void LobbyController::sendChat(const QString &text) {
  const QString message = text.trimmed().left(MaxChatLength);
  if (!m_lobby || message.isEmpty())
    return;
  const bool toTeam = m_teamChat && selfTeam() > 0;
  request(QStringLiteral("game chat message"), {{"msg", message}, {"teamMessage", toTeam}});
}

QVariantMap LobbyController::settingsForm() const {
  return m_lobby ? HostSettings::fromJson(m_lobby->settings).toVariant() : QVariantMap();
}

QVariantMap LobbyController::changeSettings(const QVariantMap &form) {
  if (!m_lobby || !isHost())
    return {};
  const HostSettings wanted = HostSettings::fromVariant(form, HostSettings::fromJson(m_lobby->settings));
  const QVariantMap errors = wanted.validate();
  if (!errors.isEmpty())
    return errors;
  const QJsonObject changes = wanted.changesFrom(m_lobby->settings);
  if (changes.isEmpty() && !communityMode())
    return {};
  request(QStringLiteral("change game settings"), {{"settingChanges", changes}, {"communityMode", false}});
  emit settingsRequested(wanted.toJson());
  return {};
}

void LobbyController::useCommunityQuiz(int quizId) {
  if (!m_lobby || !isHost())
    return;
  if (!communityMode())
    request(QStringLiteral("change game settings"), {{"settingChanges", QJsonObject()}, {"communityMode", true}});
  if (quizId > 0)
    request(QStringLiteral("select custom quiz"), {{"quizId", quizId}});
}

QDateTime LobbyController::startsAt() const {
  if (!daily())
    return {};
  return m_lobby->closeTime.isValid() ? m_lobby->closeTime : m_dailyStart;
}

void LobbyController::setDailyStart(const QDateTime &start) {
  if (start == m_dailyStart)
    return;
  m_dailyStart = start;
  if (daily())
    emit changed();
}

void LobbyController::createThemedTeam() {
  if (themed() && !hasThemedTeam())
    request(QStringLiteral("create themed team"));
}

void LobbyController::joinThemedTeam(const QString &code) {
  const QString teamCode = code.trimmed();
  if (themed() && !hasThemedTeam() && teamCode.size() == TeamCodeLength)
    request(QStringLiteral("join themed team"), {{"teamCode", teamCode}});
}

void LobbyController::joinPublicThemedTeam() {
  if (themed() && !hasThemedTeam())
    request(QStringLiteral("join public themed team"));
}

void LobbyController::leaveThemedTeam() {
  if (hasThemedTeam())
    request(QStringLiteral("leave themed team"));
}

void LobbyController::toggleThemedTeamPublic() {
  if (themedTeamHost())
    request(QStringLiteral("change themed team public state"));
}

void LobbyController::kickFromThemedTeam(const QString &playerName) {
  if (themedTeamHost() && playerName != m_selfName)
    request(QStringLiteral("kick themed team"), {{"name", playerName}});
}

void LobbyController::kick(const QString &playerName) {
  if (isHost())
    request(QStringLiteral("kick player"), {{"playerName", playerName}});
}

void LobbyController::promote(const QString &playerName) {
  if (isHost())
    request(QStringLiteral("promote host"), {{"playerName", playerName}});
}

void LobbyController::enter(const QJsonObject &response, const QString &fallbackName) {
  m_lobby = Lobby::fromJson(response, m_selfName);
  if (m_lobby->roomName.isEmpty())
    m_lobby->roomName = fallbackName;
  m_palette = TeamPalette::random();
  m_teamChat = true;
  m_pinged = false;
  m_chat.clear();
  setUnread(0, 0);
  refresh();
  emit entered();
  if (m_lobby->started && response.contains("quizState"))
    emit gameRunning(response);
}

void LobbyController::returnFromGame(const QJsonObject &lobbyInfo) {
  if (lobbyInfo.isEmpty()) {
    finish(tr("The game ended."));
    return;
  }
  const QString name = roomName();
  m_lobby = Lobby::fromJson(lobbyInfo, m_selfName);
  if (m_lobby->roomName.isEmpty())
    m_lobby->roomName = name;
  m_chat.appendNote(tr("Back in the lobby."));
  refresh();
}

void LobbyController::handleCommand(const QString &name, const QJsonValue &data) {
  if (!m_lobby)
    return;
  if (name == QLatin1String(ChatMessage)) {
    addChatMessage(data.toObject());
    return;
  }
  if (name == QLatin1String(ChatUpdate)) {
    for (const QJsonValue &message : data.toObject().value("messages").toArray())
      addChatMessage(message.toObject());
    return;
  }
  if (name == QLatin1String(SystemMessage)) {
    const QString note = data.toObject().value("message").toString();
    if (!note.isEmpty())
      m_chat.appendNote(note);
    return;
  }

  const bool wasReady = isReady();
  const Lobby::Result result = m_lobby->apply(name, data.toObject());
  switch (result.outcome) {
    case Lobby::Outcome::Ignored: return;
    case Lobby::Outcome::Ended: finish(endNotice(result.endReason)); return;
    case Lobby::Outcome::Pinged: handlePing(); return;
    case Lobby::Outcome::Started:
      m_chat.appendNote(tr("The game has started."));
      emit gameStarting(data.toObject());
      break;
    case Lobby::Outcome::Updated: break;
  }
  if (name == QLatin1String(SettingsChanged) && wasReady && !isReady())
    m_chat.appendNote(tr("Settings changed. Ready again."));
  addNotes(result.events);
  refresh();
}

void LobbyController::reset() {
  m_lobby.reset();
  m_pinged = false;
  m_chat.clear();
  setUnread(0, 0);
  refresh();
}

void LobbyController::request(const QString &command, const QJsonObject &data) {
  emit commandRequested(QString::fromLatin1(LobbyType), command, data);
}

void LobbyController::refresh() {
  const QList<Lobby::Participant> none;
  m_players.setParticipants(m_lobby ? m_lobby->players : none, hostName(), m_selfName, m_palette);
  m_spectators.setParticipants(m_lobby ? m_lobby->spectators : none, hostName(), m_selfName, m_palette);
  if (isReady() || isSpectator())
    m_pinged = false;
  emit changed();
}

void LobbyController::finish(const QString &notice) {
  reset();
  emit ended(notice);
}

void LobbyController::addChatMessage(const QJsonObject &message) {
  const QString sender = message.value("sender").toString();
  const bool isOwn = sender == m_selfName;
  const bool isTeam = message.value("teamMessage").toBool();
  const Lobby::Participant *speaker = m_lobby ? m_lobby->findPlayer(sender) : nullptr;
  const QString color = isTeam && speaker ? m_palette.colorFor(speaker->team) : QString();
  m_chat.append(sender, message.value("message").toString(), isOwn, isTeam, color);
  if (!m_chatVisible && !isOwn)
    setUnread(m_unread + 1, m_unreadTeam + (isTeam ? 1 : 0));
}

void LobbyController::addNotes(const QList<Lobby::Event> &events) {
  for (const Lobby::Event &event : events)
    m_chat.appendNote(noteFor(event));
}

void LobbyController::handlePing() {
  if (isSpectator() || isReady())
    return;
  m_pinged = true;
  m_chat.appendNote(tr("The host is waiting."));
  m_pingSound.play();
  emit changed();
}

void LobbyController::setUnread(int unread, int unreadTeam) {
  if (m_unread == unread && m_unreadTeam == unreadTeam)
    return;
  m_unread = unread;
  m_unreadTeam = unreadTeam;
  emit unreadChanged();
}
