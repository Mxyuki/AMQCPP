#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

#include <QNetworkAccessManager>
#include <QUrl>

// Looks for a newer release of the app once at launch, so the player can be offered the update.
class UpdateChecker : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(bool available READ available NOTIFY changed)
  Q_PROPERTY(QString currentVersion READ currentVersion CONSTANT)
  Q_PROPERTY(QString latestVersion READ latestVersion NOTIFY changed)
  Q_PROPERTY(QUrl notesUrl READ notesUrl NOTIFY changed)
  Q_PROPERTY(QUrl downloadUrl READ downloadUrl NOTIFY changed)

public:
  explicit UpdateChecker(QObject *parent = nullptr);

  bool available() const { return m_available; }
  QString currentVersion() const;
  QString latestVersion() const { return m_latestVersion; }
  QUrl notesUrl() const { return m_notesUrl; }
  QUrl downloadUrl() const { return m_downloadUrl; }

  void check();
  Q_INVOKABLE void dismiss();

signals:
  void changed();

private:
  void onReply(const QByteArray &body);

  QNetworkAccessManager m_network;
  bool m_available = false;
  QString m_latestVersion;
  QUrl m_notesUrl;
  QUrl m_downloadUrl;
};
