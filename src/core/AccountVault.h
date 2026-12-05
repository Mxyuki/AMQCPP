#pragma once

#include <QList>
#include <QString>

struct SavedAccount {
  QString id;
  QString username;
  QString password;
};

// Accounts the user chose to remember, kept in one file sealed with a passphrase.
class AccountVault {
public:
  explicit AccountVault(QString filePath);

  bool exists() const;
  bool isUnlocked() const { return m_unlocked; }
  const QList<SavedAccount> &accounts() const { return m_accounts; }
  const SavedAccount *find(const QString &id) const;

  bool create(const QString &passphrase);
  bool unlock(const QString &passphrase);
  void lock();
  bool destroy();

  // Adds the account, or updates the password when the username is already saved.
  bool save(const QString &username, const QString &password);
  bool remove(const QString &id);

private:
  bool persist() const;

  QString m_filePath;
  QString m_passphrase;
  QList<SavedAccount> m_accounts;
  bool m_unlocked = false;
};
