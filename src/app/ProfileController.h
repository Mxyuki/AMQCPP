#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

#include <QJsonObject>
#include <QJsonValue>
#include <QTimer>
#include <QVariantMap>

// Looks up one player's public profile on request, for the profile card.
class ProfileController : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(bool loading READ loading NOTIFY changed)
  Q_PROPERTY(QString error READ error NOTIFY changed)
  Q_PROPERTY(QVariantMap profile READ profile NOTIFY changed)

public:
  explicit ProfileController(QObject *parent = nullptr);

  bool loading() const { return m_loading; }
  QString error() const { return m_error; }
  QVariantMap profile() const { return m_profile; }

  Q_INVOKABLE void load(const QString &playerName);

  void handleCommand(const QString &name, const QJsonValue &data);
  void reset();

signals:
  void commandRequested(const QString &type, const QString &command, const QJsonObject &data);
  void changed();

private:
  void fail(const QString &error);

  QTimer m_timeout;
  QVariantMap m_profile;
  QString m_error;
  bool m_loading = false;
};
