#include "AmqSession.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkCookie>
#include <QNetworkCookieJar>
#include <QNetworkReply>
#include <QUrlQuery>

namespace {

constexpr int HttpUnauthorized = 401;
constexpr int HttpRateLimited = 429;

QString describeFailure(QNetworkReply *reply) {
  switch (reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt()) {
    case HttpUnauthorized:
      return QStringLiteral("Wrong username or password");
    case HttpRateLimited:
      return QStringLiteral("Too many attempts, wait a minute and retry");
    default:
      return reply->errorString();
  }
}

}  // namespace

AmqSession::AmqSession(QObject *parent) : QObject(parent) {
  m_network.setRedirectPolicy(QNetworkRequest::NoLessSafeRedirectPolicy);
}

void AmqSession::signIn(const QUrl &baseUrl, const QString &username, const QString &password) {
  m_baseUrl = baseUrl;
  const QJsonObject credentials{{"username", username}, {"password", password}, {"stayLoggedIn", false}};

  postJson(QStringLiteral("signIn"), credentials, [this](const QByteArray &response) {
    const QJsonObject result = QJsonDocument::fromJson(response).object();
    if (!result.value("verified").toBool()) {
      emit failed(QStringLiteral("Email not verified: %1").arg(result.value("email").toString()));
      return;
    }
    if (result.value("alreadyOnline").toBool()) {
      emit alreadyOnline();
      return;
    }
    fetchSocketEndpoint();
  });
}

void AmqSession::continueAlreadyOnline() {
  postJson(QStringLiteral("alreadyOnlineLogin"), {{"continueLogin", true}},
           [this](const QByteArray &) { fetchSocketEndpoint(); });
}

void AmqSession::postJson(const QString &path, const QJsonObject &body,
                          std::function<void(const QByteArray &)> onSuccess) {
  QNetworkRequest request(endpoint(path));
  request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));

  QNetworkReply *reply = m_network.post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
  connect(reply, &QNetworkReply::finished, this, [this, reply, onSuccess = std::move(onSuccess)] {
    reply->deleteLater();
    if (reply->error() != QNetworkReply::NoError) {
      emit failed(describeFailure(reply));
      return;
    }
    onSuccess(reply->readAll());
  });
}

void AmqSession::fetchSocketEndpoint() {
  QNetworkReply *reply = m_network.get(QNetworkRequest(endpoint(QStringLiteral("socketToken"))));
  connect(reply, &QNetworkReply::finished, this, [this, reply] {
    reply->deleteLater();
    if (reply->error() != QNetworkReply::NoError) {
      emit failed(describeFailure(reply));
      return;
    }

    // The server answers with a JSON document encoded as a JSON string.
    const QByteArray raw = reply->readAll();
    QJsonDocument document = QJsonDocument::fromJson(raw);
    if (document.isNull() || !document.isObject()) {
      const QString inner = QJsonDocument::fromJson("[" + raw + "]").array().first().toString();
      document = QJsonDocument::fromJson(inner.toUtf8());
    }
    const QJsonObject package = document.object();
    if (!package.contains("token")) {
      emit failed(QStringLiteral("Unexpected /socketToken response"));
      return;
    }

    QUrl socketUrl;
    socketUrl.setScheme(QStringLiteral("wss"));
    socketUrl.setHost(QStringLiteral("socket.") + m_baseUrl.host());
    socketUrl.setPort(package.value("port").toVariant().toInt());
    socketUrl.setPath(QStringLiteral("/socket.io/"));
    socketUrl.setQuery(QUrlQuery{{"EIO", "4"}, {"transport", "websocket"}, {"token", package.value("token").toString()}});
    emit socketEndpointReady(socketUrl, cookieHeader());
  });
}

QUrl AmqSession::endpoint(const QString &path) const {
  QUrl url = m_baseUrl;
  url.setPath(QStringLiteral("/") + path);
  return url;
}

QByteArray AmqSession::cookieHeader() const {
  QByteArray header;
  for (const QNetworkCookie &cookie : m_network.cookieJar()->cookiesForUrl(m_baseUrl)) {
    if (!header.isEmpty())
      header += "; ";
    header += cookie.toRawForm(QNetworkCookie::NameAndValueOnly);
  }
  return header;
}
