#include "UserSettingsController.h"

#include <QVariantMap>

#include "ServerStrings.h"

namespace {

constexpr auto SettingsType = "settings";
constexpr auto LibraryType = "library";
constexpr auto LoginMessage = "login complete";
constexpr auto ListUpdateResult = "anime list update result";
constexpr auto ListUpdateCommand = "update anime list";

QString siteName(int site) {
  switch (static_cast<UserSettings::Site>(site)) {
    case UserSettings::Site::MyAnimeList: return QObject::tr("MyAnimeList");
    case UserSettings::Site::AniList: return QObject::tr("AniList");
    case UserSettings::Site::Kitsu: return QObject::tr("Kitsu");
    case UserSettings::Site::AnimeOshi: return QObject::tr("AnimeOshi");
  }
  return {};
}

}  // namespace

QString UserSettingsController::statusName(int status) {
  switch (static_cast<UserSettings::Status>(status)) {
    case UserSettings::Status::Watching: return QObject::tr("Watching");
    case UserSettings::Status::Completed: return QObject::tr("Completed");
    case UserSettings::Status::OnHold: return QObject::tr("On hold");
    case UserSettings::Status::Dropped: return QObject::tr("Dropped");
    case UserSettings::Status::Planning: return QObject::tr("Plan to watch");
  }
  return {};
}

void UserSettingsController::setAutoSkipGuess(bool on) {
  if (m_settings.autoSkipGuess == on)
    return;
  m_settings.autoSkipGuess = on;
  request(QString::fromLatin1(SettingsType), QStringLiteral("update auto vote skip guess"), {{"autoVote", on}});
  emit changed();
}

void UserSettingsController::setAutoSkipReplay(bool on) {
  if (m_settings.autoSkipReplay == on)
    return;
  m_settings.autoSkipReplay = on;
  request(QString::fromLatin1(SettingsType), QStringLiteral("update auto vote skip replay"), {{"autoVote", on}});
  emit changed();
}

QVariantList UserSettingsController::lists() const {
  QVariantList result;
  for (int site = 0; site < UserSettings::SiteCount; ++site) {
    const UserSettings::ListAccount &account = m_settings.lists[site];
    result.append(QVariantMap{{"site", site},
                              {"name", siteName(site)},
                              {"username", account.username},
                              {"lastUpdate", account.lastUpdate}});
  }
  return result;
}

QVariantList UserSettingsController::statuses() const {
  QVariantList result;
  for (int status = 0; status < UserSettings::StatusCount; ++status)
    result.append(QVariantMap{{"status", status}, {"name", statusName(status)}, {"on", m_settings.statuses[status]}});
  return result;
}

void UserSettingsController::updateList(int site, const QString &username) {
  if (m_updatingSite >= 0 || site < 0 || site >= UserSettings::SiteCount)
    return;
  m_updatingSite = site;
  m_pendingUsername = username.trimmed();
  m_listMessage.clear();
  const QString listType = UserSettings::listType(static_cast<UserSettings::Site>(site));
  request(QString::fromLatin1(LibraryType), QString::fromLatin1(ListUpdateCommand),
          {{"newUsername", m_pendingUsername}, {"listType", listType}});
  emit changed();
}

void UserSettingsController::setStatus(int status, bool on) {
  if (status < 0 || status >= UserSettings::StatusCount || m_settings.statuses[status] == on)
    return;
  m_settings.statuses[status] = on;
  request(QString::fromLatin1(SettingsType), UserSettings::statusCommand(static_cast<UserSettings::Status>(status)),
          {{"on", on}});
  emit changed();
}

void UserSettingsController::handleCommand(const QString &name, const QJsonValue &data) {
  if (name == QLatin1String(LoginMessage)) {
    m_settings = UserSettings::fromLogin(data.toObject());
    emit changed();
    emit listsChanged();
    return;
  }
  if (name == QLatin1String(ListUpdateResult)) {
    finishListUpdate(data.toObject());
    return;
  }
  if (const int site = UserSettings::siteOfDateEvent(name); site >= 0) {
    m_settings.lists[site].lastUpdate = UserSettings::dateOnly(data.toString());
    emit listsChanged();
  }
}

void UserSettingsController::reset() {
  m_settings = {};
  m_listMessage.clear();
  m_updatingSite = -1;
  emit changed();
  emit listsChanged();
}

void UserSettingsController::request(const QString &type, const QString &command, const QJsonObject &data) {
  emit commandRequested(type, command, data);
}

void UserSettingsController::finishListUpdate(const QJsonObject &result) {
  m_listMessageIsError = !result.value("success").toBool();
  m_listMessage = serverStrings().translate(result.value("message").toString());
  const bool linked = !m_listMessageIsError && m_updatingSite >= 0;
  if (linked)
    m_settings.lists[m_updatingSite].username = m_pendingUsername;
  m_updatingSite = -1;
  emit changed();
  if (linked)
    emit listsChanged();
}
