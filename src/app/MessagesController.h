#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

#include <QHash>
#include <QJsonObject>
#include <QJsonValue>
#include <QUrl>

#include <map>
#include <memory>

#include "ChatModel.h"

class FriendListModel;

// Direct messages with friends, one conversation each. AMQ keeps no history, so they last as long as the session.
class MessagesController : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(QString partner READ partner NOTIFY partnerChanged)
  Q_PROPERTY(ChatModel *conversation READ conversation NOTIFY partnerChanged)
  Q_PROPERTY(bool partnerOnline READ partnerOnline NOTIFY partnerStateChanged)
  Q_PROPERTY(QUrl partnerAvatarUrl READ partnerAvatarUrl NOTIFY partnerStateChanged)
  Q_PROPERTY(int unread READ unread NOTIFY unreadChanged)

public:
  explicit MessagesController(FriendListModel *friends, QObject *parent = nullptr);

  QString partner() const { return m_partner; }
  ChatModel *conversation();
  bool partnerOnline() const;
  QUrl partnerAvatarUrl() const;
  int unread() const { return m_unreadTotal; }

  Q_INVOKABLE void open(const QString &friendName);
  Q_INVOKABLE void close();
  Q_INVOKABLE void send(const QString &text);

  void handleCommand(const QString &name, const QJsonValue &data);
  void reset();

signals:
  void commandRequested(const QString &type, const QString &command, const QJsonObject &data);
  void partnerChanged();
  void partnerStateChanged();
  void unreadChanged();

private:
  ChatModel *conversationWith(const QString &name);
  void receive(const QString &sender, const QString &text);
  void rename(const QString &oldName, const QString &newName);
  void setUnread(const QString &name, int count);
  void request(const QString &command, const QJsonObject &data);

  FriendListModel *m_friends;
  std::map<QString, std::unique_ptr<ChatModel>> m_conversations;
  QHash<QString, int> m_unread;
  ChatModel m_none;
  QString m_partner;
  int m_unreadTotal = 0;
};
