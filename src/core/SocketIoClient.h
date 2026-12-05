#pragma once

#include <QJsonArray>
#include <QJsonValue>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QUrl>
#include <QWebSocket>

// Minimal Socket.IO v4 client (Engine.IO v4 over WebSocket, default namespace only).
class SocketIoClient : public QObject {
  Q_OBJECT

public:
  explicit SocketIoClient(QObject *parent = nullptr);

  void open(const QUrl &url, const QByteArray &cookieHeader);
  void close();
  void emitEvent(const QString &name, const QJsonValue &payload);
  bool isConnected() const { return m_connected; }

signals:
  void connected();
  void disconnected();
  void eventReceived(const QString &name, const QJsonArray &arguments);
  void errorOccurred(const QString &message);

private:
  void handleText(const QString &packet);
  void handleEngineOpen(const QString &body);
  void handleSocketPacket(const QString &packet);
  void armPingWatchdog();
  void reset();

  QWebSocket m_socket;
  QTimer m_pingWatchdog;
  bool m_connected = false;
};
