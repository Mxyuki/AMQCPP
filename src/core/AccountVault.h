#pragma once

#include <QList>
#include <QString>

struct SavedAccount {
  QString id;
  QString username;
  QString password;
};

// Accounts the user chose to remember, kept in one sealed file. The key is random and made on the device, kept in a
// file of its own, so nobody types a passphrase. A file sealed with a passphrase by an older version stays locked
// until unlock() opens it once and seals it again with the device key.
class AccountVault {
public:
  explicit AccountVault(QString filePath);

  bool isUnlocked() const { return m_unlocked; }
  const QList<SavedAccount> &accounts() const { return m_accounts; }
  const SavedAccount *find(const QString &id) const;

  // Opens the file with the device key; true when there is nothing to open yet.
  bool open();
  bool unlock(const QString &passphrase);
  bool destroy();

  // Adds the account, or updates the password when the username is already saved.
  bool save(const QString &username, const QString &password);
  bool remove(const QString &id);

private:
  bool exists() const;
  bool read(const QString &secret);
  QString deviceKey(bool create) const;
  bool persist() const;

  QString m_filePath;
  QString m_keyPath;
  QList<SavedAccount> m_accounts;
  bool m_unlocked = false;
};
