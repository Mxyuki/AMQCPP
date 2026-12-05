#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QObject>
#include <QUrl>

#include <functional>

// Signs in over HTTP and resolves the Socket.IO endpoint the web client would use.
class AmqSession : public QObject {
  Q_OBJECT

public:
  explicit AmqSession(QObject *parent = nullptr);

  void signIn(const QUrl &baseUrl, const QString &username, const QString &password);
  void continueAlreadyOnline();

signals:
  void alreadyOnline();
  void socketEndpointReady(const QUrl &socketUrl, const QByteArray &cookieHeader);
  void failed(const QString &message);

private:
  void postJson(const QString &path, const QJsonObject &body, std::function<void(const QByteArray &)> onSuccess);
  void fetchSocketEndpoint();
  QUrl endpoint(const QString &path) const;
  QByteArray cookieHeader() const;

  QNetworkAccessManager m_network;
  QUrl m_baseUrl;
};
