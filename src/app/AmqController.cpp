#include "AmqController.h"

#include <QClipboard>
#include <QFile>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QTimer>
#include <QTextStream>

#include "ServerStrings.h"

namespace {

constexpr auto CommandEvent = "command";
constexpr auto DefaultServer = "https://animemusicquiz.com";
constexpr auto CommandCatalogResource = ":/qt/qml/Amq/assets/commands.json";
constexpr auto AlertMessage = "alert";
constexpr auto PopoutMessage = "popout message";
// The first server test waits for the start-up downloads (avatars, lists) to end, so they don't slow it down.
constexpr int ServerTestDelayMs = 15000;

QString toCompactJson(const QJsonValue &value) {
  if (value.isString())
    return value.toString();
  if (value.isObject())
    return QString::fromUtf8(QJsonDocument(value.toObject()).toJson(QJsonDocument::Compact));
  if (value.isArray())
    return QString::fromUtf8(QJsonDocument(value.toArray()).toJson(QJsonDocument::Compact));
  return value.toVariant().toString();
}

}  // namespace

AmqController::AmqController(const QString &vaultPath, QObject *parent)
    : QObject(parent),
      m_friendsController(m_roomBrowser.model()),
      m_messages(m_friendsController.model()),
      m_customQuizzes(&m_session),
      m_library(&m_session),
      m_training(&m_library, &m_history),
      m_accounts(vaultPath) {
  loadCommandCatalog();
  m_serverTestDelay.setSingleShot(true);
  m_serverTestDelay.setInterval(ServerTestDelayMs);
  // A song playing would share the bandwidth: the test waits until the player is out of rooms.
  connect(&m_serverTestDelay, &QTimer::timeout, this, [this] {
    if (m_roomBrowser.inRoom())
      m_serverTestDelay.start();
    else
      m_mediaServers.testOnce();
  });
  connect(&m_roomBrowser, &RoomBrowser::commandRequested, this, &AmqController::transmit);
  connect(&m_friendsController, &FriendsController::commandRequested, this, &AmqController::transmit);
  connect(&m_messages, &MessagesController::commandRequested, this, &AmqController::transmit);
  connect(&m_profileController, &ProfileController::commandRequested, this, &AmqController::transmit);
  connect(&m_lobbyController, &LobbyController::commandRequested, this, &AmqController::transmit);
  connect(&m_customQuizzes, &CustomQuizController::commandRequested, this, &AmqController::transmit);
  connect(&m_quizController, &QuizController::commandRequested, this, &AmqController::transmit);
  connect(&m_settingsController, &UserSettingsController::commandRequested, this, &AmqController::transmit);
  connect(&m_library, &LibraryController::commandRequested, this, &AmqController::transmit);
  connect(&m_quizController, &QuizController::songRevealed, &m_library, &LibraryController::recordReveal);
  connect(this, &AmqController::connectedChanged, this, [this] { m_library.setOnline(connected()); });
  connect(&m_roomBrowser, &RoomBrowser::hostRequested, &m_presets, &HostPresetsController::rememberLast);
  connect(&m_lobbyController, &LobbyController::settingsRequested, &m_presets, &HostPresetsController::rememberLast);
  connect(&m_settingsController, &UserSettingsController::changed, this, [this] {
    m_quizController.setAutoSkip(m_settingsController.autoSkipGuess(), m_settingsController.autoSkipReplay());
    const auto &statuses = m_settingsController.values().statuses;
    m_library.setIncludedStatuses(QList<bool>(statuses.begin(), statuses.end()));
  });
  connect(&m_quizController, &QuizController::gameRecorded, &m_history, &HistoryController::add);
  connectTraining();
  connectRanked();
  connect(&m_avatars, &AvatarController::commandRequested, this, &AmqController::transmit);
  connect(&m_lobbyController, &LobbyController::gameStarting, this, [this](const QJsonObject &starting) {
    prepareQuiz();
    m_quizController.begin(starting, m_lobbyController.isSpectator(), m_lobbyController.isHost(),
                           m_lobbyController.skipGuessing(), m_lobbyController.skipReplay(),
                           m_lobbyController.palette());
  });
  connect(&m_lobbyController, &LobbyController::gameRunning, this, [this](const QJsonObject &joined) {
    prepareQuiz();
    m_quizController.resume(joined, m_lobbyController.isHost(), m_lobbyController.skipGuessing(),
                            m_lobbyController.skipReplay(), m_lobbyController.palette());
  });
  connect(&m_quizController, &QuizController::finished, &m_lobbyController, &LobbyController::returnFromGame);
  connect(&m_roomBrowser, &RoomBrowser::joined, &m_lobbyController, &LobbyController::enter);
  connect(&m_lobbyController, &LobbyController::ended, &m_roomBrowser, &RoomBrowser::forgetRoom);
  connect(&m_lobbyController, &LobbyController::ended, &m_quizController, &QuizController::reset);
  connect(&m_session, &AmqSession::alreadyOnline, this, [this] {
    m_askingTakeover = true;
    emit askingTakeoverChanged();
    setStatus(tr("This account is already online"), false);
  });
  connect(&m_session, &AmqSession::socketEndpointReady, this, [this](const QUrl &url, const QByteArray &cookies) {
    setStatus(tr("Opening socket"), true);
    m_socket.open(url, cookies);
  });
  connect(&m_session, &AmqSession::failed, this, [this](const QString &message) {
    m_pendingAccount.reset();
    setStatus(message, false, true);
  });

  connect(&m_socket, &SocketIoClient::connected, this, [this] {
    if (rememberPendingAccount())
      setStatus(tr("Connected"), false);
    else
      setStatus(tr("Connected, but the account could not be saved"), false, true);
    emit connectedChanged();
  });
  connect(&m_socket, &SocketIoClient::disconnected, this, [this] {
    m_roomBrowser.reset();
    m_messages.reset();
    m_friendsController.reset();
    m_profileController.reset();
    m_lobbyController.reset();
    m_customQuizzes.reset();
    m_quizController.reset();
    m_settingsController.reset();
    m_training.reset();
    m_ranked.reset();
    m_avatars.reset();
    dismissNotice();
    setStatus(tr("Disconnected"), false);
    emit connectedChanged();
  });
  connect(&m_socket, &SocketIoClient::errorOccurred, this, [this](const QString &message) {
    m_pendingAccount.reset();
    setStatus(message, false, true);
  });
  connect(&m_socket, &SocketIoClient::eventReceived, this, &AmqController::handleEvent);
}

// The socket closes while members are destroyed, and its signals reach the other members: stop listening first.
AmqController::~AmqController() {
  m_socket.disconnect(this);
}

void AmqController::signIn(const QString &username, const QString &password, bool remember) {
  if (m_busy)
    return;
  if (remember && m_accounts.vaultState() == AccountsModel::VaultState::Locked) {
    setStatus(tr("Unlock your saved accounts before saving another one"), false, true);
    return;
  }
  m_pendingAccount = remember ? std::optional<PendingAccount>({username, password}) : std::nullopt;
  signInWithServer(QString::fromLatin1(DefaultServer), username, password);
}

void AmqController::signInSaved(const QString &accountId) {
  if (m_busy)
    return;
  const auto account = m_accounts.credentials(accountId);
  if (!account) {
    setStatus(tr("This saved account is no longer available"), false, true);
    return;
  }
  m_pendingAccount.reset();
  signInWithServer(QString::fromLatin1(DefaultServer), account->username, account->password);
}

void AmqController::signInWithServer(const QString &baseUrl, const QString &username, const QString &password) {
  if (m_busy)
    return;
  setUsername(username);
  setStatus(tr("Signing in"), true);
  m_session.signIn(QUrl::fromUserInput(baseUrl), username, password);
}

void AmqController::takeOverSession() {
  m_askingTakeover = false;
  emit askingTakeoverChanged();
  setStatus(tr("Taking over session"), true);
  m_session.continueAlreadyOnline();
}

void AmqController::disconnectFromServer() {
  m_socket.close();
}

QVariantMap AmqController::sendCommand(const QString &type, const QString &command, const QVariantMap &values) {
  const CommandCatalog::Command *known = m_catalog.find(type, command);
  if (!known) {
    setStatus(tr("Unknown command: %1").arg(command), false, true);
    return {{"command", tr("This command is not in the list.")}};
  }

  const CommandCatalog::Payload payload = CommandCatalog::buildPayload(*known, values);
  if (!payload.isValid())
    return payload.errors;

  transmit(type, command, payload.data);
  return {};
}

void AmqController::transmit(const QString &type, const QString &command, const QJsonObject &data) {
  const QJsonObject message{{"type", type}, {"command", command}, {"data", data}};
  record(QStringLiteral("→ %1").arg(command), toCompactJson(message));
  if (m_replaying) {
    for (const QJsonObject &reply : m_replayReplies.values(command))
      scheduleReplayEvent(reply, reply.value("delay").toInt());
    return;
  }
  m_socket.emitEvent(CommandEvent, message);
}

void AmqController::replay(const QString &eventsFile) {
  QFile file(eventsFile);
  if (!file.open(QIODevice::ReadOnly)) {
    setStatus(tr("Couldn't read %1").arg(eventsFile), false, true);
    return;
  }
  m_replaying = true;
  emit connectedChanged();

  int elapsed = 0;
  for (const QJsonValue &entry : QJsonDocument::fromJson(file.readAll()).array()) {
    const QJsonObject event = entry.toObject();
    if (event.contains("when")) {
      m_replayReplies.insert(event.value("when").toString(), event);
      continue;
    }
    elapsed += event.value("delay").toInt();
    scheduleReplayEvent(event, elapsed);
  }
}

void AmqController::scheduleReplayEvent(const QJsonObject &event, int delayMs) {
  if (event.contains("joinRoom")) {
    QTimer::singleShot(delayMs, this, [this, id = event.value("joinRoom").toInt()] { m_roomBrowser.join(id); });
    return;
  }
  const QJsonObject message{{"command", event.value("command")}, {"data", event.value("data")}};
  QTimer::singleShot(delayMs, this, [this, message] { handleEvent(QString::fromLatin1(CommandEvent), {message}); });
}

void AmqController::loadCommandCatalog() {
  QFile file(QString::fromLatin1(CommandCatalogResource));
  if (!file.open(QIODevice::ReadOnly))
    return;
  m_catalog = CommandCatalog::fromJson(file.readAll());
  m_commandList = m_catalog.toVariantList();
}

void AmqController::handleLogin(const QJsonObject &login) {
  const QString self = login.value("self").toString();
  if (!self.isEmpty()) {
    setUsername(self);
    m_lobbyController.setSelfName(self);
    m_quizController.setSelfName(self);
  }
  setAvatar(Avatar::fromJson(login.value("avatar").toObject().value("avatar").toObject()));
  if (!m_replaying)
    m_accounts.rememberAvatar(self, m_avatar.headUrl());
  m_quizController.requestNames();
  if (!m_replaying)
    m_serverTestDelay.start();
}

void AmqController::setAvatar(const Avatar &avatar) {
  m_avatar = avatar;
  emit avatarUrlChanged();
}

void AmqController::setUsername(const QString &username) {
  if (m_username == username)
    return;
  m_username = username;
  emit usernameChanged();
}

bool AmqController::rememberPendingAccount() {
  if (!m_pendingAccount)
    return true;
  const bool saved = m_accounts.save(m_pendingAccount->username, m_pendingAccount->password);
  m_pendingAccount.reset();
  return saved;
}

void AmqController::setStatus(const QString &status, bool busy, bool isError) {
  if (m_status != status || m_statusIsError != isError) {
    m_status = status;
    m_statusIsError = isError;
    emit statusChanged();
  }
  if (m_busy != busy) {
    m_busy = busy;
    emit busyChanged();
  }
  if (m_echoToConsole)
    QTextStream(stdout) << "[status] " << status << Qt::endl;
}

void AmqController::record(const QString &name, const QString &payload) {
  m_log.append(name, payload);
  if (m_echoToConsole)
    QTextStream(stdout) << name << ' ' << payload.left(300) << Qt::endl;
}

void AmqController::handleEvent(const QString &name, const QJsonArray &arguments) {
  if (name == QLatin1String(CommandEvent) && !arguments.isEmpty()) {
    const QJsonObject payload = arguments.first().toObject();
    const QString command = payload.value("command").toString();
    const QJsonValue data = payload.value("data");
    record(command, toCompactJson(data));
    if (command == QLatin1String("login complete"))
      handleLogin(data.toObject());
    m_roomBrowser.handleCommand(command, data);
    m_friendsController.handleCommand(command, data);
    m_messages.handleCommand(command, data);
    m_profileController.handleCommand(command, data);
    m_lobbyController.handleCommand(command, data);
    m_customQuizzes.handleCommand(command, data);
    m_quizController.handleCommand(command, data);
    m_settingsController.handleCommand(command, data);
    m_library.handleCommand(command, data);
    m_training.handleCommand(command, data);
    m_ranked.handleCommand(command, data);
    m_avatars.handleCommand(command, data,
                            m_quizController.isSelfPlayer(data.toObject().value("gamePlayerId").toInt(-1)));
    const QJsonObject fields = data.toObject();
    if (command == QLatin1String(AlertMessage))
      showServerAlert(serverStrings().translate(fields.value("title").toString()),
                      serverStrings().translate(fields.value("message").toString(),
                                                fields.value("parameters").toObject()));
    else if (command == QLatin1String(PopoutMessage))
      showServerAlert(serverStrings().translate(fields.value("header").toString()),
                      serverStrings().translate(fields.value("message").toString()));
    return;
  }
  record(name, toCompactJson(arguments.size() == 1 ? arguments.first() : QJsonValue(arguments)));
}

void AmqController::copyText(const QString &text) {
  QGuiApplication::clipboard()->setText(text);
}

bool AmqController::saveText(const QUrl &file, const QString &text) {
  QFile output(file.isLocalFile() ? file.toLocalFile() : file.toString());
  const QByteArray bytes = text.toUtf8();
  return output.open(QIODevice::WriteOnly | QIODevice::Truncate) && output.write(bytes) == bytes.size();
}

void AmqController::dismissNotice() {
  if (m_noticeTitle.isEmpty() && m_noticeText.isEmpty())
    return;
  m_noticeTitle.clear();
  m_noticeText.clear();
  emit noticeChanged();
}

// A room that couldn't be joined or opened is explained where the player asked for it; anything else is a notice.
void AmqController::showServerAlert(const QString &title, const QString &text) {
  const QString reason = text.isEmpty() ? title : QStringLiteral("%1: %2").arg(title, text);
  if (m_roomBrowser.failJoining(reason))
    return;
  m_noticeTitle = title;
  m_noticeText = text;
  emit noticeChanged();
}

void AmqController::prepareQuiz() {
  m_quizController.setRoomName(m_lobbyController.roomName());
  m_quizController.setGameMode(m_lobbyController.gameMode());
  m_quizController.setRoomSettings(m_lobbyController.roomSettings());
  m_quizController.setFriends(m_friendsController.model()->names());
}

void AmqController::connectRanked() {
  connect(&m_ranked, &RankedController::commandRequested, this, &AmqController::transmit);
  connect(&m_ranked, &RankedController::joinRequested, &m_roomBrowser, &RoomBrowser::joinRanked);
  connect(&m_ranked, &RankedController::clockChanged, this,
          [this] { m_lobbyController.setDailyStart(m_ranked.nextStart()); });
}

// Training runs are custom quizzes the app saves, hosts and refreshes itself.
void AmqController::connectTraining() {
  connect(&m_training, &TrainingController::commandRequested, this, &AmqController::transmit);
  connect(&m_quizController, &QuizController::songRevealed, &m_training, &TrainingController::recordReveal);
  connect(&m_quizController, &QuizController::gameRecorded, &m_training, &TrainingController::finishGame);
  connect(&m_lobbyController, &LobbyController::ended, &m_training, &TrainingController::leaveRoom);
  connect(&m_training, &TrainingController::hostRequested, &m_roomBrowser, &RoomBrowser::hostCustomQuiz);
  connect(&m_training, &TrainingController::quizRefreshRequested, &m_lobbyController,
          &LobbyController::useCommunityQuiz);
}
