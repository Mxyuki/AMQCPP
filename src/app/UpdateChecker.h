#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

#include <QNetworkAccessManager>
#include <QPointer>
#include <QSaveFile>
#include <QUrl>

class QNetworkReply;

// Looks for a newer release of the app once at launch, then downloads and opens its installer on request.
class UpdateChecker : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(bool available READ available NOTIFY changed)
  Q_PROPERTY(State state READ state NOTIFY changed)
  Q_PROPERTY(QString currentVersion READ currentVersion CONSTANT)
  Q_PROPERTY(QString latestVersion READ latestVersion NOTIFY changed)
  Q_PROPERTY(QUrl notesUrl READ notesUrl NOTIFY changed)
  Q_PROPERTY(qint64 receivedBytes READ receivedBytes NOTIFY progressChanged)
  Q_PROPERTY(qint64 totalBytes READ totalBytes NOTIFY progressChanged)

public:
  enum class State { Offered, Downloading, Installing, Failed };
  Q_ENUM(State)

  explicit UpdateChecker(QObject *parent = nullptr);

  bool available() const { return m_available; }
  State state() const { return m_state; }
  QString currentVersion() const;
  QString latestVersion() const { return m_latestVersion; }
  QUrl notesUrl() const { return m_notesUrl; }
  qint64 receivedBytes() const { return m_receivedBytes; }
  qint64 totalBytes() const { return m_totalBytes; }

  void check();
  Q_INVOKABLE void install();
  Q_INVOKABLE void cancel();
  Q_INVOKABLE void dismiss();

signals:
  void changed();
  void progressChanged();

private:
  void onReleaseReply(const QByteArray &body);
  void onDownloadData();
  void onDownloadFinished();
  void discardInstaller();
  void openInstaller(const QString &path);
  void setState(State state);
  QString installerPath() const;

  QNetworkAccessManager m_network;
  bool m_available = false;
  State m_state = State::Offered;
  QString m_latestVersion;
  QUrl m_notesUrl;
  QUrl m_downloadUrl;
  QPointer<QNetworkReply> m_download;
  QSaveFile m_installer;
  qint64 m_receivedBytes = 0;
  qint64 m_totalBytes = 0;
};
