#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

// How the app draws itself on this device: the avatars' movement can be turned off on a slow machine.
class DisplaySettings : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_SINGLETON
  Q_PROPERTY(bool animateAvatars READ animateAvatars WRITE setAnimateAvatars NOTIFY animateAvatarsChanged)

public:
  explicit DisplaySettings(QObject *parent = nullptr);

  bool animateAvatars() const { return m_animateAvatars; }
  void setAnimateAvatars(bool animate);

signals:
  void animateAvatarsChanged();

private:
  bool m_animateAvatars = true;
};
