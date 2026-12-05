#pragma once

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

#include <optional>

#include "AccountVault.h"

// Saved accounts for the sign-in page. Passwords never leave C++: QML only sees ids and usernames.
class AccountsModel : public QAbstractListModel {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(VaultState vaultState READ vaultState NOTIFY vaultStateChanged)
  Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
  enum class VaultState { Missing, Locked, Unlocked };
  Q_ENUM(VaultState)

  enum Role { IdRole = Qt::UserRole + 1, UsernameRole };

  explicit AccountsModel(const QString &vaultPath, QObject *parent = nullptr);

  VaultState vaultState() const;

  int rowCount(const QModelIndex &parent = {}) const override;
  QVariant data(const QModelIndex &index, int role) const override;
  QHash<int, QByteArray> roleNames() const override;

  Q_INVOKABLE bool create(const QString &passphrase);
  Q_INVOKABLE bool unlock(const QString &passphrase);
  Q_INVOKABLE void remove(const QString &id);
  Q_INVOKABLE void forgetAll();

  std::optional<SavedAccount> credentials(const QString &id) const;
  bool save(const QString &username, const QString &password);

signals:
  void vaultStateChanged();
  void countChanged();

private:
  void reload();

  AccountVault m_vault;
};
