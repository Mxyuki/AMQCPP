#pragma once

#include <QNetworkAccessManager>
#include <QQmlNetworkAccessManagerFactory>

// QML images come from the AMQ image server. Keeping them on disk means each avatar is downloaded once.
class CachedNetworkAccessManager : public QNetworkAccessManager {
  Q_OBJECT

public:
  explicit CachedNetworkAccessManager(QObject *parent = nullptr);

protected:
  QNetworkReply *createRequest(Operation operation, const QNetworkRequest &request,
                               QIODevice *body = nullptr) override;
};

class CachedNetworkAccessManagerFactory : public QQmlNetworkAccessManagerFactory {
public:
  QNetworkAccessManager *create(QObject *parent) override;
};
