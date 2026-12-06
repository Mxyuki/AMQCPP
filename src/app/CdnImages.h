#pragma once

#include <QObject>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

// AMQ's own pictures for the interface: schedule badges, emotes, currencies, game categories.
class CdnImages : public QObject {
  Q_OBJECT
  QML_NAMED_ELEMENT(Cdn)
  QML_SINGLETON

public:
  using QObject::QObject;

  Q_INVOKABLE QUrl badge(const QString &fileName, int size = 100) const;
  Q_INVOKABLE QUrl emote(const QString &name, int size = 100) const;
  Q_INVOKABLE QUrl medal(const QString &name, int size = 100) const;
  Q_INVOKABLE QUrl ticket(int tier, int size = 50) const;
  Q_INVOKABLE QUrl currency(const QString &name, int size = 30) const;
  Q_INVOKABLE QUrl background(const QString &fileName, int size = 400) const;
  Q_INVOKABLE QUrl gameCategory(const QString &name) const;
  Q_INVOKABLE QUrl noteIcon() const;
  Q_INVOKABLE QUrl storeIcon(const QString &avatarName, const QString &outfitName) const;
};
