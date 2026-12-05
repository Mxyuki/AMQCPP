#include "AccountVault.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRandomGenerator>
#include <QSaveFile>
#include <QUuid>

#include <algorithm>
#include <array>

#include "SecretBox.h"

namespace {

constexpr auto AccountsKey = "accounts";
constexpr auto IdKey = "id";
constexpr auto UsernameKey = "username";
constexpr auto PasswordKey = "password";
constexpr auto KeySuffix = ".key";
constexpr int DeviceKeyWords = 8;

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

AccountVault::AccountVault(QString filePath)
    : m_filePath(std::move(filePath)), m_keyPath(m_filePath + QLatin1String(KeySuffix)) {}

bool AccountVault::exists() const {
  return QFileInfo::exists(m_filePath);
}

const SavedAccount *AccountVault::find(const QString &id) const {
  const auto match = std::ranges::find(m_accounts, id, &SavedAccount::id);
  return match == m_accounts.end() ? nullptr : &*match;
}

bool AccountVault::open() {
  m_accounts.clear();
  m_unlocked = false;
  if (!exists()) {
    m_unlocked = true;
    return true;
  }
  const QString key = deviceKey(false);
  return !key.isEmpty() && read(key);
}

bool AccountVault::unlock(const QString &passphrase) {
  return read(passphrase) && persist();
}

bool AccountVault::destroy() {
  m_accounts.clear();
  m_unlocked = true;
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

bool AccountVault::read(const QString &secret) {
  QFile file(m_filePath);
  if (!file.open(QIODevice::ReadOnly))
    return false;
  const auto plainText = SecretBox::open(file.readAll(), secret);
  if (!plainText)
    return false;
  m_accounts = deserialize(*plainText);
  m_unlocked = true;
  return true;
}

QString AccountVault::deviceKey(bool create) const {
  QFile existing(m_keyPath);
  if (existing.open(QIODevice::ReadOnly))
    return QString::fromLatin1(existing.readAll().trimmed());
  if (!create)
    return {};

  std::array<quint32, DeviceKeyWords> words{};
  QRandomGenerator::system()->fillRange(words.data(), DeviceKeyWords);
  const QByteArray key =
      QByteArray(reinterpret_cast<const char *>(words.data()), sizeof(words)).toBase64();
  QDir().mkpath(QFileInfo(m_keyPath).absolutePath());
  QSaveFile file(m_keyPath);
  if (!file.open(QIODevice::WriteOnly))
    return {};
  file.write(key);
  if (!file.commit())
    return {};
  QFile::setPermissions(m_keyPath, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
  return QString::fromLatin1(key);
}

bool AccountVault::persist() const {
  const QString key = deviceKey(true);
  if (key.isEmpty())
    return false;
  QDir().mkpath(QFileInfo(m_filePath).absolutePath());
  QSaveFile file(m_filePath);
  if (!file.open(QIODevice::WriteOnly))
    return false;
  file.write(SecretBox::seal(serialize(m_accounts), key));
  return file.commit();
}
