#pragma once

#include <QMultiHash>
#include <QObject>
#include <QTimer>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <optional>

#include "AccountsModel.h"
#include "AmqSession.h"
#include "Avatar.h"
#include "AvatarController.h"
#include "CommandCatalog.h"
#include "CustomQuizController.h"
#include "EventLogModel.h"
#include "FriendsController.h"
#include "HistoryController.h"
#include "HostPresetsController.h"
#include "LibraryController.h"
#include "LobbyController.h"
#include "MediaServers.h"
#include "MessagesController.h"
#include "ProfileController.h"
#include "QuizController.h"
#include "RankedController.h"
#include "RoomBrowser.h"
#include "SocketIoClient.h"
#include "TrainingController.h"
#include "UpdateChecker.h"
#include "UserSettingsController.h"

class AmqController : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(QString status READ status NOTIFY statusChanged)
  Q_PROPERTY(bool statusIsError READ statusIsError NOTIFY statusChanged)
  Q_PROPERTY(QString username READ username NOTIFY usernameChanged)
  Q_PROPERTY(QVariantList commands READ commands CONSTANT)
  Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
  Q_PROPERTY(bool connected READ connected NOTIFY connectedChanged)
  Q_PROPERTY(bool askingTakeover READ askingTakeover NOTIFY askingTakeoverChanged)
  Q_PROPERTY(EventLogModel *log READ log CONSTANT)
  Q_PROPERTY(RoomBrowser *rooms READ rooms CONSTANT)
  Q_PROPERTY(FriendsController *friends READ friends CONSTANT)
  Q_PROPERTY(MessagesController *messages READ messages CONSTANT)
  Q_PROPERTY(ProfileController *profile READ profile CONSTANT)
  Q_PROPERTY(LobbyController *lobby READ lobby CONSTANT)
  Q_PROPERTY(CustomQuizController *customQuizzes READ customQuizzes CONSTANT)
  Q_PROPERTY(QuizController *quiz READ quiz CONSTANT)
  Q_PROPERTY(UserSettingsController *settings READ settings CONSTANT)
  Q_PROPERTY(HostPresetsController *presets READ presets CONSTANT)
  Q_PROPERTY(HistoryController *history READ history CONSTANT)
  Q_PROPERTY(LibraryController *library READ library CONSTANT)
  Q_PROPERTY(TrainingController *training READ training CONSTANT)
  Q_PROPERTY(RankedController *ranked READ ranked CONSTANT)
  Q_PROPERTY(AvatarController *avatars READ avatars CONSTANT)
  Q_PROPERTY(UpdateChecker *updates READ updates CONSTANT)
  Q_PROPERTY(MediaServers *mediaServers READ mediaServers CONSTANT)
  Q_PROPERTY(QString noticeTitle READ noticeTitle NOTIFY noticeChanged)
  Q_PROPERTY(QString noticeText READ noticeText NOTIFY noticeChanged)
  Q_PROPERTY(QUrl avatarUrl READ avatarUrl NOTIFY avatarUrlChanged)
  Q_PROPERTY(AccountsModel *accounts READ accounts CONSTANT)

public:
  explicit AmqController(const QString &vaultPath, QObject *parent = nullptr);
  ~AmqController() override;

  QString status() const { return m_status; }
  bool statusIsError() const { return m_statusIsError; }
  QString username() const { return m_username; }
  QVariantList commands() const { return m_commandList; }
  bool busy() const { return m_busy; }
  bool connected() const { return m_socket.isConnected() || m_replaying; }
  bool askingTakeover() const { return m_askingTakeover; }
  EventLogModel *log() { return &m_log; }
  RoomBrowser *rooms() { return &m_roomBrowser; }
  FriendsController *friends() { return &m_friendsController; }
  MessagesController *messages() { return &m_messages; }
  ProfileController *profile() { return &m_profileController; }
  LobbyController *lobby() { return &m_lobbyController; }
  CustomQuizController *customQuizzes() { return &m_customQuizzes; }
  QuizController *quiz() { return &m_quizController; }
  UserSettingsController *settings() { return &m_settingsController; }
  HostPresetsController *presets() { return &m_presets; }
  HistoryController *history() { return &m_history; }
  LibraryController *library() { return &m_library; }
  TrainingController *training() { return &m_training; }
  RankedController *ranked() { return &m_ranked; }
  AvatarController *avatars() { return &m_avatars; }
  UpdateChecker *updates() { return &m_updates; }
  MediaServers *mediaServers() { return &m_mediaServers; }
  QString noticeTitle() const { return m_noticeTitle; }
  QString noticeText() const { return m_noticeText; }
  QUrl avatarUrl() const { return m_avatar.headUrl(); }
  AccountsModel *accounts() { return &m_accounts; }

  void setEchoToConsole(bool enabled) { m_echoToConsole = enabled; }
  void replay(const QString &eventsFile);
  void signInWithServer(const QString &baseUrl, const QString &username, const QString &password);

  Q_INVOKABLE void signIn(const QString &username, const QString &password, bool remember);
  Q_INVOKABLE void signInSaved(const QString &accountId);
  Q_INVOKABLE void takeOverSession();
  Q_INVOKABLE void disconnectFromServer();
  Q_INVOKABLE QVariantMap sendCommand(const QString &type, const QString &command, const QVariantMap &values);
  Q_INVOKABLE void clearLog() { m_log.clear(); }
  Q_INVOKABLE void dismissNotice();
  Q_INVOKABLE void copyText(const QString &text);
  // Writes the text to a file the person picked (a content URL on Android); false when it couldn't.
  Q_INVOKABLE bool saveText(const QUrl &file, const QString &text);

signals:
  void statusChanged();
  void usernameChanged();
  void avatarUrlChanged();
  void busyChanged();
  void connectedChanged();
  void askingTakeoverChanged();
  void noticeChanged();

private:
  struct PendingAccount {
    QString username;
    QString password;
  };

  void transmit(const QString &type, const QString &command, const QJsonObject &data);
  void loadCommandCatalog();
  void setUsername(const QString &username);
  void scheduleReplayEvent(const QJsonObject &event, int delayMs);
  void handleLogin(const QJsonObject &login);
  void setAvatar(const Avatar &avatar);
  bool rememberPendingAccount();
  void setStatus(const QString &status, bool busy, bool isError = false);
  void record(const QString &name, const QString &payload);
  void handleEvent(const QString &name, const QJsonArray &arguments);
  void showServerAlert(const QString &title, const QString &text);
  void connectTraining();
  void connectRanked();
  void prepareQuiz();

  AmqSession m_session;
  SocketIoClient m_socket;
  CommandCatalog m_catalog;
  QVariantList m_commandList;
  EventLogModel m_log;
  RoomBrowser m_roomBrowser;
  FriendsController m_friendsController;
  MessagesController m_messages;
  ProfileController m_profileController;
  LobbyController m_lobbyController;
  CustomQuizController m_customQuizzes;
  QuizController m_quizController;
  UserSettingsController m_settingsController;
  HostPresetsController m_presets;
  HistoryController m_history;
  LibraryController m_library;
  TrainingController m_training;
  RankedController m_ranked;
  AvatarController m_avatars;
  UpdateChecker m_updates;
  MediaServers m_mediaServers;
  QTimer m_serverTestDelay;
  Avatar m_avatar;
  AccountsModel m_accounts;
  std::optional<PendingAccount> m_pendingAccount;
  QString m_username;
  QString m_noticeTitle;
  QString m_noticeText;
  QString m_status = tr("Not connected");
  bool m_statusIsError = false;
  bool m_busy = false;
  bool m_askingTakeover = false;
  bool m_echoToConsole = false;
  bool m_replaying = false;
  QMultiHash<QString, QJsonObject> m_replayReplies;
};
