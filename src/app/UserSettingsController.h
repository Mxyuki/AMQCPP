#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

#include <QJsonObject>
#include <QJsonValue>
#include <QVariantList>

#include "UserSettings.h"

// The player's game options on the settings page: automatic skip votes, and the anime lists the game draws from.
// Every change goes straight to the server, which keeps the settings with the account.
class UserSettingsController : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(bool autoSkipGuess READ autoSkipGuess WRITE setAutoSkipGuess NOTIFY changed)
  Q_PROPERTY(bool autoSkipReplay READ autoSkipReplay WRITE setAutoSkipReplay NOTIFY changed)
  Q_PROPERTY(QVariantList lists READ lists NOTIFY listsChanged)
  Q_PROPERTY(QVariantList statuses READ statuses NOTIFY changed)
  Q_PROPERTY(int updatingSite READ updatingSite NOTIFY changed)
  Q_PROPERTY(QString listMessage READ listMessage NOTIFY changed)
  Q_PROPERTY(bool listMessageIsError READ listMessageIsError NOTIFY changed)

public:
  // The name of a watch status, as AMQ numbers them from 0 (watching) to 4 (plan to watch).
  static QString statusName(int status);
  using QObject::QObject;

  bool autoSkipGuess() const { return m_settings.autoSkipGuess; }
  bool autoSkipReplay() const { return m_settings.autoSkipReplay; }
  void setAutoSkipGuess(bool on);
  void setAutoSkipReplay(bool on);
  QVariantList lists() const;
  QVariantList statuses() const;
  const UserSettings &values() const { return m_settings; }
  int updatingSite() const { return m_updatingSite; }
  QString listMessage() const { return m_listMessage; }
  bool listMessageIsError() const { return m_listMessageIsError; }

  // Links the account on one list site; an empty name removes it.
  Q_INVOKABLE void updateList(int site, const QString &username);
  Q_INVOKABLE void setStatus(int status, bool on);

  void handleCommand(const QString &name, const QJsonValue &data);
  void reset();

signals:
  void commandRequested(const QString &type, const QString &command, const QJsonObject &data);
  void changed();
  // Only when an account or its last sync changes, so the fields being typed in are left alone otherwise.
  void listsChanged();

private:
  void request(const QString &type, const QString &command, const QJsonObject &data);
  void finishListUpdate(const QJsonObject &result);

  UserSettings m_settings;
  QString m_listMessage;
  QString m_pendingUsername;
  int m_updatingSite = -1;
  bool m_listMessageIsError = false;
};
