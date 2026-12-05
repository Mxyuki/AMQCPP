#include "UpdateChecker.h"

#include <QCoreApplication>
#include <QNetworkReply>
#include <QNetworkRequest>

#include "AppRelease.h"

namespace {

constexpr auto LatestReleaseUrl = "https://api.github.com/repos/Mxyuki/AMQCPP/releases/latest";
constexpr auto UserAgent = "AMQClient";
constexpr auto GitHubJson = "application/vnd.github+json";

constexpr AppRelease::Platform CurrentPlatform =
#ifdef Q_OS_ANDROID
    AppRelease::Platform::Android;
#else
    AppRelease::Platform::Windows;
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
      onReply(reply->readAll());
  });
}

void UpdateChecker::dismiss() {
  m_available = false;
  emit changed();
}

void UpdateChecker::onReply(const QByteArray &body) {
  const std::optional<AppRelease> release = AppRelease::fromGitHub(body, CurrentPlatform);
  if (!release || !AppRelease::isNewer(release->version, currentVersion()))
    return;
  m_latestVersion = release->version;
  m_notesUrl = release->notesUrl;
  m_downloadUrl = release->downloadUrl;
  m_available = true;
  emit changed();
}
