#include "AccountsModel.h"

AccountsModel::AccountsModel(const QString &vaultPath, QObject *parent)
    : QAbstractListModel(parent), m_vault(vaultPath) {
  m_vault.open();
}

AccountsModel::VaultState AccountsModel::vaultState() const {
  return m_vault.isUnlocked() ? VaultState::Unlocked : VaultState::Locked;
}

int AccountsModel::rowCount(const QModelIndex &parent) const {
  return parent.isValid() ? 0 : static_cast<int>(m_vault.accounts().size());
}

QVariant AccountsModel::data(const QModelIndex &index, int role) const {
  if (!index.isValid() || index.row() >= rowCount())
    return {};
  const SavedAccount &account = m_vault.accounts().at(index.row());
  switch (role) {
    case IdRole:
      return account.id;
    case UsernameRole:
      return account.username;
    default:
      return {};
  }
}

QHash<int, QByteArray> AccountsModel::roleNames() const {
  return {{IdRole, "id"}, {UsernameRole, "username"}};
}

bool AccountsModel::unlock(const QString &passphrase) {
  if (!m_vault.unlock(passphrase))
    return false;
  reload();
  return true;
}

void AccountsModel::remove(const QString &id) {
  if (m_vault.remove(id))
    reload();
}

void AccountsModel::forgetAll() {
  if (m_vault.destroy())
    reload();
}

std::optional<SavedAccount> AccountsModel::credentials(const QString &id) const {
  const SavedAccount *account = m_vault.find(id);
  if (!account)
    return std::nullopt;
  return *account;
}

bool AccountsModel::save(const QString &username, const QString &password) {
  if (!m_vault.save(username, password))
    return false;
  reload();
  return true;
}

void AccountsModel::reload() {
  beginResetModel();
  endResetModel();
  emit countChanged();
  emit vaultStateChanged();
}
