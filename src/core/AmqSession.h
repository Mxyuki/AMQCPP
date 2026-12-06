#pragma once

#include <QByteArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QObject>
#include <QUrl>
#include <QUrlQuery>

#include <functional>

// Signs in over HTTP and resolves the Socket.IO endpoint the web client would use.
class AmqSession : public QObject {
  Q_OBJECT

public:
  explicit AmqSession(QObject *parent = nullptr);

  void signIn(const QUrl &baseUrl, const QString &username, const QString &password);
  void continueAlreadyOnline();
  // A GET on the site with the signed-in session, for the few lists AMQ serves over HTTP.
  void getJson(const QString &path, const QUrlQuery &query, std::function<void(const QJsonDocument &)> onSuccess,
               std::function<void(const QString &)> onFailure);
  // The same, for a body too large to parse here: the caller gets the raw bytes.
  void get(const QString &path, const QUrlQuery &query, std::function<void(const QByteArray &)> onSuccess,
           std::function<void(const QString &)> onFailure);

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
