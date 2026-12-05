#include "AppRelease.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>

namespace {

constexpr auto WindowsSuffix = ".exe";
constexpr auto AndroidSuffix = ".apk";

QList<int> versionNumbers(QString version) {
  if (version.startsWith(QLatin1Char('v')) || version.startsWith(QLatin1Char('V')))
    version.remove(0, 1);
  QList<int> numbers;
  for (const QString &part : version.split(QLatin1Char('.')))
    numbers.append(part.toInt());
  return numbers;
}

QUrl assetFor(const QJsonArray &assets, AppRelease::Platform platform) {
  const QLatin1String suffix(platform == AppRelease::Platform::Android ? AndroidSuffix : WindowsSuffix);
  for (const QJsonValue &asset : assets) {
    const QJsonObject object = asset.toObject();
    if (object.value("name").toString().endsWith(suffix, Qt::CaseInsensitive))
      return QUrl(object.value("browser_download_url").toString());
  }
  return {};
}

}  // namespace

std::optional<AppRelease> AppRelease::fromGitHub(const QByteArray &json, Platform platform) {
  const QJsonObject release = QJsonDocument::fromJson(json).object();
  const QString tag = release.value("tag_name").toString();
  if (tag.isEmpty() || release.value("draft").toBool() || release.value("prerelease").toBool())
    return std::nullopt;

  AppRelease result;
  result.version = tag.startsWith(QLatin1Char('v')) ? tag.mid(1) : tag;
  result.notesUrl = QUrl(release.value("html_url").toString());
  result.downloadUrl = assetFor(release.value("assets").toArray(), platform);
  if (result.downloadUrl.isEmpty())
    result.downloadUrl = result.notesUrl;
  return result;
}

bool AppRelease::isNewer(const QString &candidate, const QString &current) {
  const QList<int> newer = versionNumbers(candidate);
  const QList<int> older = versionNumbers(current);
  for (qsizetype index = 0; index < std::max(newer.size(), older.size()); ++index) {
    const int left = newer.value(index);
    const int right = older.value(index);
    if (left != right)
      return left > right;
  }
  return false;
}
