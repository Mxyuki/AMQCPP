#include "MessagesController.h"

#include "FriendListModel.h"

namespace {

constexpr auto SocialType = "social";
constexpr auto Incoming = "chat message";
constexpr auto Delivered = "chat message response";
constexpr auto FriendRenamed = "friend name change";
// AMQ's chat box refuses longer messages.
constexpr int MaxMessageLength = 92;

}  // namespace

MessagesController::MessagesController(FriendListModel *friends, QObject *parent)
    : QObject(parent), m_friends(friends) {
  connect(friends, &QAbstractItemModel::dataChanged, this, &MessagesController::partnerStateChanged);
  connect(friends, &QAbstractItemModel::modelReset, this, &MessagesController::partnerStateChanged);
}

ChatModel *MessagesController::conversation() {
  return m_partner.isEmpty() ? &m_none : conversationWith(m_partner);
}

bool MessagesController::partnerOnline() const {
  const Friend *partner = m_friends->find(m_partner);
  return partner && partner->online;
}

QUrl MessagesController::partnerAvatarUrl() const {
  const Friend *partner = m_friends->find(m_partner);
  return partner ? partner->avatar.headUrl() : QUrl();
}

void MessagesController::open(const QString &friendName) {
  if (m_partner == friendName)
    return;
  close();
  m_partner = friendName;
  request(QStringLiteral("opened chat"), {{"target", friendName}});
  setUnread(friendName, 0);
  emit partnerChanged();
  emit partnerStateChanged();
}

void MessagesController::close() {
  if (m_partner.isEmpty())
    return;
  request(QStringLiteral("closed chat"), {{"target", m_partner}});
  m_partner.clear();
  emit partnerChanged();
  emit partnerStateChanged();
}

void MessagesController::send(const QString &text) {
  const QString message = text.trimmed().left(MaxMessageLength);
  if (m_partner.isEmpty() || message.isEmpty())
    return;
  request(QString::fromLatin1(Incoming), {{"target", m_partner}, {"message", message}});
}

// Our own lines appear once the server confirms them, as AMQ's chat box does.
void MessagesController::handleCommand(const QString &name, const QJsonValue &data) {
  const QJsonObject payload = data.toObject();
  if (name == QLatin1String(Incoming))
    receive(payload.value("sender").toString(), payload.value("message").toString());
  else if (name == QLatin1String(Delivered))
    conversationWith(payload.value("target").toString())->append({}, payload.value("msg").toString(), true);
  else if (name == QLatin1String(FriendRenamed))
    rename(payload.value("oldName").toString(), payload.value("newName").toString());
}

void MessagesController::reset() {
  m_partner.clear();
  m_conversations.clear();
  m_unread.clear();
  m_unreadTotal = 0;
  emit partnerChanged();
  emit partnerStateChanged();
  emit unreadChanged();
}

ChatModel *MessagesController::conversationWith(const QString &name) {
  std::unique_ptr<ChatModel> &conversation = m_conversations[name];
  if (!conversation)
    conversation = std::make_unique<ChatModel>();
  return conversation.get();
}

// Only friends for now: anyone else could write without a way to answer.
void MessagesController::receive(const QString &sender, const QString &text) {
  if (!m_friends->find(sender))
    return;
  conversationWith(sender)->append(sender, text, false);
  if (sender != m_partner)
    setUnread(sender, m_unread.value(sender) + 1);
}

void MessagesController::rename(const QString &oldName, const QString &newName) {
  if (auto node = m_conversations.extract(oldName)) {
    node.key() = newName;
    m_conversations.insert(std::move(node));
  }
  const int count = m_unread.take(oldName);
  if (count > 0)
    m_unread.insert(newName, count);
  m_friends->setUnread(newName, count);
  if (m_partner != oldName)
    return;
  m_partner = newName;
  emit partnerChanged();
}

void MessagesController::setUnread(const QString &name, int count) {
  const int previous = m_unread.value(name);
  if (previous == count)
    return;
  if (count > 0)
    m_unread.insert(name, count);
  else
    m_unread.remove(name);
  m_unreadTotal += count - previous;
  m_friends->setUnread(name, count);
  emit unreadChanged();
}

void MessagesController::request(const QString &command, const QJsonObject &data) {
  emit commandRequested(QString::fromLatin1(SocialType), command, data);
}
