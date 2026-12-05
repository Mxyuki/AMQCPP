#include "CachedNetworkAccessManager.h"

#include <QDir>
#include <QNetworkDiskCache>
#include <QNetworkRequest>
#include <QStandardPaths>

namespace {

constexpr auto CacheFolder = "images";
constexpr qint64 CacheSizeBytes = 200LL * 1024 * 1024;

}  // namespace

CachedNetworkAccessManager::CachedNetworkAccessManager(QObject *parent) : QNetworkAccessManager(parent) {
  auto *cache = new QNetworkDiskCache(this);
  cache->setCacheDirectory(QDir(QStandardPaths::writableLocation(QStandardPaths::CacheLocation))
                               .filePath(QString::fromLatin1(CacheFolder)));
  cache->setMaximumCacheSize(CacheSizeBytes);
  setCache(cache);
}

QNetworkReply *CachedNetworkAccessManager::createRequest(Operation operation, const QNetworkRequest &request,
                                                         QIODevice *body) {
  QNetworkRequest cached(request);
  cached.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::PreferCache);
  return QNetworkAccessManager::createRequest(operation, cached, body);
}

QNetworkAccessManager *CachedNetworkAccessManagerFactory::create(QObject *parent) {
  return new CachedNetworkAccessManager(parent);
}
