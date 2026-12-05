#include "UpdateChecker.h"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QStandardPaths>

#ifdef Q_OS_ANDROID
#include <QJniObject>
#endif

#include "AppRelease.h"

namespace {

constexpr auto LatestReleaseUrl = "https://api.github.com/repos/Mxyuki/AMQCPP/releases/latest";
constexpr auto UserAgent = "AMQClient";
constexpr auto GitHubJson = "application/vnd.github+json";

#ifdef Q_OS_ANDROID
constexpr AppRelease::Platform CurrentPlatform = AppRelease::Platform::Android;
constexpr auto InstallerSuffix = ".apk";
// The installer must sit in the app's own files folder, the one Qt's file provider shares with Android's installer.
constexpr auto InstallerLocation = QStandardPaths::AppDataLocation;
constexpr auto ActivityClass = "io/github/mxyuki/amqclient/AmqActivity";
#else
constexpr AppRelease::Platform CurrentPlatform = AppRelease::Platform::Windows;
constexpr auto InstallerSuffix = ".exe";
constexpr auto InstallerLocation = QStandardPaths::TempLocation;
#endif

}  // namespace

UpdateChecker::UpdateChecker(QObject *parent) : QObject(parent) {}

QString UpdateChecker::currentVersion() const {
  return QCoreApplication::applicationVersion();
}

void UpdateChecker::check() {
  QNetworkRequest request(QUrl(QString::fromLatin1(LatestReleaseUrl)));
  request.setHeader(QNetworkRequest::UserAgentHeader, QString::fromLatin1(UserAgent));
  request.setRawHeader("Accept", GitHubJson);
  QNetworkReply *reply = m_network.get(request);
  connect(reply, &QNetworkReply::finished, this, [this, reply] {
    reply->deleteLater();
    if (reply->error() == QNetworkReply::NoError)
      onReleaseReply(reply->readAll());
  });
}

void UpdateChecker::install() {
  // Back from an installer the player closed: the file is already here.
  if (m_state == State::Installing) {
    openInstaller(m_installer.fileName());
    return;
  }
  // Without an installer asset the release page is the only way to update.
  if (!m_downloadUrl.path().endsWith(QLatin1String(InstallerSuffix))) {
    QDesktopServices::openUrl(m_downloadUrl);
    dismiss();
    return;
  }
  m_installer.setFileName(installerPath());
  if (!m_installer.open(QIODevice::WriteOnly)) {
    setState(State::Failed);
    return;
  }
  m_receivedBytes = 0;
  m_totalBytes = 0;
  emit progressChanged();

  QNetworkRequest request(m_downloadUrl);
  request.setHeader(QNetworkRequest::UserAgentHeader, QString::fromLatin1(UserAgent));
  m_download = m_network.get(request);
  connect(m_download, &QNetworkReply::readyRead, this, &UpdateChecker::onDownloadData);
  connect(m_download, &QNetworkReply::downloadProgress, this, [this](qint64 received, qint64 total) {
    m_receivedBytes = received;
    m_totalBytes = total;
    emit progressChanged();
  });
  connect(m_download, &QNetworkReply::finished, this, &UpdateChecker::onDownloadFinished);
  setState(State::Downloading);
}

void UpdateChecker::cancel() {
  if (m_download)
    m_download->abort();
  setState(State::Offered);
}

void UpdateChecker::dismiss() {
  cancel();
  m_available = false;
  emit changed();
}

void UpdateChecker::onReleaseReply(const QByteArray &body) {
  const std::optional<AppRelease> release = AppRelease::fromGitHub(body, CurrentPlatform);
  if (!release || !AppRelease::isNewer(release->version, currentVersion()))
    return;
  m_latestVersion = release->version;
  m_notesUrl = release->notesUrl;
  m_downloadUrl = release->downloadUrl;
  m_available = true;
  emit changed();
}

void UpdateChecker::onDownloadData() {
  m_installer.write(m_download->readAll());
}

void UpdateChecker::onDownloadFinished() {
  QNetworkReply *reply = m_download;
  reply->deleteLater();
  if (reply->error() != QNetworkReply::NoError) {
    discardInstaller();
    if (reply->error() != QNetworkReply::OperationCanceledError)
      setState(State::Failed);
    return;
  }
  m_installer.write(reply->readAll());
  if (!m_installer.commit()) {
    setState(State::Failed);
    return;
  }
  setState(State::Installing);
  openInstaller(m_installer.fileName());
}

void UpdateChecker::discardInstaller() {
  // A save file only closes through commit, which writes nothing once writing was cancelled.
  m_installer.cancelWriting();
  m_installer.commit();
}

void UpdateChecker::openInstaller(const QString &path) {
#ifdef Q_OS_ANDROID
  const QJniObject javaPath = QJniObject::fromString(path);
  const bool opened = QJniObject::callStaticMethod<jboolean>(ActivityClass, "installPackage",
                                                             "(Ljava/lang/String;)Z", javaPath.object<jstring>());
  if (!opened)
    setState(State::Failed);
#else
  // The setup replaces the running files, so the app steps aside once it starts.
  if (!QProcess::startDetached(path)) {
    setState(State::Failed);
    return;
  }
  QCoreApplication::quit();
#endif
}

void UpdateChecker::setState(State state) {
  if (m_state == state)
    return;
  m_state = state;
  emit changed();
}

QString UpdateChecker::installerPath() const {
  const QDir folder(QStandardPaths::writableLocation(InstallerLocation));
  folder.mkpath(QStringLiteral("."));
  return folder.filePath(m_downloadUrl.fileName());
}
