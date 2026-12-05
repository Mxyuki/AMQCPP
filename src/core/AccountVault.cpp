#include "AccountVault.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QUuid>

#include <algorithm>

#include "SecretBox.h"

namespace {

constexpr auto AccountsKey = "accounts";
constexpr auto IdKey = "id";
constexpr auto UsernameKey = "username";
constexpr auto PasswordKey = "password";

QByteArray serialize(const QList<SavedAccount> &accounts) {
  QJsonArray array;
  for (const SavedAccount &account : accounts) {
    array.append(QJsonObject{{IdKey, account.id}, {UsernameKey, account.username}, {PasswordKey, account.password}});
  }
  return QJsonDocument(QJsonObject{{AccountsKey, array}}).toJson(QJsonDocument::Compact);
}

QList<SavedAccount> deserialize(const QByteArray &json) {
  QList<SavedAccount> accounts;
  const QJsonArray array = QJsonDocument::fromJson(json).object().value(AccountsKey).toArray();
  for (const QJsonValue &value : array) {
    const QJsonObject object = value.toObject();
    accounts.append({object.value(IdKey).toString(), object.value(UsernameKey).toString(),
                     object.value(PasswordKey).toString()});
  }
  return accounts;
}

}  // namespace

AccountVault::AccountVault(QString filePath) : m_filePath(std::move(filePath)) {}

bool AccountVault::exists() const {
  return QFileInfo::exists(m_filePath);
}

const SavedAccount *AccountVault::find(const QString &id) const {
  const auto match = std::ranges::find(m_accounts, id, &SavedAccount::id);
  return match == m_accounts.end() ? nullptr : &*match;
}

bool AccountVault::create(const QString &passphrase) {
  m_passphrase = passphrase;
  m_accounts.clear();
  m_unlocked = persist();
  return m_unlocked;
}

bool AccountVault::unlock(const QString &passphrase) {
  QFile file(m_filePath);
  if (!file.open(QIODevice::ReadOnly))
    return false;
  const auto plainText = SecretBox::open(file.readAll(), passphrase);
  if (!plainText)
    return false;

  m_accounts = deserialize(*plainText);
  m_passphrase = passphrase;
  m_unlocked = true;
  return true;
}

void AccountVault::lock() {
  m_passphrase.clear();
  m_accounts.clear();
  m_unlocked = false;
}

bool AccountVault::destroy() {
  lock();
  return !exists() || QFile::remove(m_filePath);
}

bool AccountVault::save(const QString &username, const QString &password) {
  if (!m_unlocked)
    return false;
  const auto existing = std::ranges::find(m_accounts, username, &SavedAccount::username);
  if (existing != m_accounts.end())
    existing->password = password;
  else
    m_accounts.append({QUuid::createUuid().toString(QUuid::WithoutBraces), username, password});
  return persist();
}

bool AccountVault::remove(const QString &id) {
  if (!m_unlocked)
    return false;
  const auto removed = m_accounts.removeIf([&id](const SavedAccount &account) { return account.id == id; });
  return removed > 0 && persist();
}

bool AccountVault::persist() const {
  QDir().mkpath(QFileInfo(m_filePath).absolutePath());
  QSaveFile file(m_filePath);
  if (!file.open(QIODevice::WriteOnly))
    return false;
  file.write(SecretBox::seal(serialize(m_accounts), m_passphrase));
  return file.commit();
}
