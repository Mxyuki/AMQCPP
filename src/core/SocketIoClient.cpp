#include "SocketIoClient.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>

namespace {

constexpr char EngineOpen = '0';
constexpr char EngineClose = '1';
constexpr char EnginePing = '2';
constexpr char EnginePong = '3';
constexpr char EngineMessage = '4';

constexpr char SocketConnect = '0';
constexpr char SocketDisconnect = '1';
constexpr char SocketEvent = '2';
constexpr char SocketConnectError = '4';

constexpr int DefaultPingIntervalMs = 25000;
constexpr int DefaultPingTimeoutMs = 20000;

QJsonDocument parseJson(const QString &text) {
  return QJsonDocument::fromJson(text.toUtf8());
}

}  // namespace

SocketIoClient::SocketIoClient(QObject *parent) : QObject(parent) {
  m_pingWatchdog.setSingleShot(true);
  m_pingWatchdog.setInterval(DefaultPingIntervalMs + DefaultPingTimeoutMs);

  connect(&m_socket, &QWebSocket::textMessageReceived, this, &SocketIoClient::handleText);
  connect(&m_socket, &QWebSocket::disconnected, this, [this] {
    reset();
    emit disconnected();
  });
  connect(&m_socket, &QWebSocket::errorOccurred, this, [this] { emit errorOccurred(m_socket.errorString()); });
  connect(&m_pingWatchdog, &QTimer::timeout, this, [this] {
    emit errorOccurred(QStringLiteral("Server stopped sending pings"));
    m_socket.close();
  });
}

void SocketIoClient::open(const QUrl &url, const QByteArray &cookieHeader) {
  QNetworkRequest request(url);
  request.setRawHeader("Cookie", cookieHeader);
  request.setRawHeader("Origin", QStringLiteral("https://%1").arg(url.host().section('.', 1)).toUtf8());
  m_socket.open(request);
}

void SocketIoClient::close() {
  m_socket.close();
}

void SocketIoClient::emitEvent(const QString &name, const QJsonValue &payload) {
  if (!m_connected)
    return;
  const QJsonDocument body(QJsonArray{name, payload});
  m_socket.sendTextMessage(QStringLiteral("%1%2").arg(EngineMessage).arg(SocketEvent) + body.toJson(QJsonDocument::Compact));
}

void SocketIoClient::handleText(const QString &packet) {
  if (packet.isEmpty())
    return;

  const QString body = packet.mid(1);
  switch (packet.at(0).toLatin1()) {
    case EngineOpen:
      handleEngineOpen(body);
      break;
    case EngineClose:
      m_socket.close();
      break;
    case EnginePing:
      m_socket.sendTextMessage(QString(QLatin1Char(EnginePong)));
      armPingWatchdog();
      break;
    case EngineMessage:
      handleSocketPacket(body);
      break;
    default:
      break;
  }
}

void SocketIoClient::handleEngineOpen(const QString &body) {
  const QJsonObject handshake = parseJson(body).object();
  const int interval = handshake.value("pingInterval").toInt(DefaultPingIntervalMs);
  const int timeout = handshake.value("pingTimeout").toInt(DefaultPingTimeoutMs);
  m_pingWatchdog.setInterval(interval + timeout);
  armPingWatchdog();

  m_socket.sendTextMessage(QStringLiteral("%1%2").arg(EngineMessage).arg(SocketConnect));
}

void SocketIoClient::handleSocketPacket(const QString &packet) {
  if (packet.isEmpty())
    return;

  const QString body = packet.mid(1);
  switch (packet.at(0).toLatin1()) {
    case SocketConnect:
      m_connected = true;
      emit connected();
      break;
    case SocketDisconnect:
      m_socket.close();
      break;
    case SocketConnectError:
      emit errorOccurred(QStringLiteral("Socket refused: %1").arg(body));
      m_socket.close();
      break;
    case SocketEvent: {
      const QJsonArray parts = parseJson(body).array();
      if (parts.isEmpty())
        break;
      QJsonArray arguments = parts;
      arguments.removeFirst();
      emit eventReceived(parts.first().toString(), arguments);
      break;
    }
    default:
      break;
  }
}

void SocketIoClient::armPingWatchdog() {
  m_pingWatchdog.start();
}

void SocketIoClient::reset() {
  m_pingWatchdog.stop();
  m_connected = false;
}
