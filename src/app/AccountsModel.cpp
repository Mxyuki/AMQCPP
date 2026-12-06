#include "AccountsModel.h"

#include "AppSettings.h"

namespace {

constexpr auto AvatarGroup = "accountAvatars";

// AMQ names are case-insensitive: the name typed at sign-in and the one the server answers may differ in case.
QString avatarKey(const QString &username) {
  return QLatin1String(AvatarGroup) + '/' + username.toLower();
}

}  // namespace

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
    case AvatarRole:
      return QUrl(appSettings()->value(avatarKey(account.username)).toString());
    default:
      return {};
  }
}

QHash<int, QByteArray> AccountsModel::roleNames() const {
  return {{IdRole, "id"}, {UsernameRole, "username"}, {AvatarRole, "avatar"}};
}

bool AccountsModel::unlock(const QString &passphrase) {
  if (!m_vault.unlock(passphrase))
    return false;
  reload();
  return true;
}

void AccountsModel::remove(const QString &id) {
  const SavedAccount *account = m_vault.find(id);
  if (account)
    appSettings()->remove(avatarKey(account->username));
  if (m_vault.remove(id))
    reload();
}

void AccountsModel::rememberAvatar(const QString &username, const QUrl &head) {
  if (username.isEmpty())
    return;
  appSettings()->setValue(avatarKey(username), head.toString());
  for (int row = 0; row < rowCount(); ++row) {
    if (m_vault.accounts().at(row).username.compare(username, Qt::CaseInsensitive) == 0)
      emit dataChanged(index(row), index(row), {AvatarRole});
  }
}

void AccountsModel::forgetAll() {
  appSettings()->remove(QLatin1String(AvatarGroup));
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
