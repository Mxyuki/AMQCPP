#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

// How much of the window the phone's status bar, navigation bar and keyboard cover, as Android reports it. The UI
// keeps its content clear of them; on the desktop every value stays zero.
class SystemInsets : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_SINGLETON
  Q_PROPERTY(qreal top READ top NOTIFY changed)
  Q_PROPERTY(qreal left READ left NOTIFY changed)
  Q_PROPERTY(qreal right READ right NOTIFY changed)
  Q_PROPERTY(qreal bottom READ bottom NOTIFY changed)
  Q_PROPERTY(qreal keyboard READ keyboard NOTIFY changed)

public:
  static SystemInsets *instance();
  static SystemInsets *create(QQmlEngine *, QJSEngine *);
  // Starts receiving the values from Android; call once the app runs.
  static void attach();

  qreal top() const { return m_top; }
  qreal left() const { return m_left; }
  qreal right() const { return m_right; }
  qreal bottom() const { return m_bottom; }
  qreal keyboard() const { return m_keyboard; }

  // Asks Android directly for the keyboard, for the times Qt's own request does not open it.
  Q_INVOKABLE void showKeyboard() const;

  void update(int top, int left, int right, int bottom, int keyboard);

signals:
  void changed();

private:
  SystemInsets() = default;

  qreal m_top = 0;
  qreal m_left = 0;
  qreal m_right = 0;
  qreal m_bottom = 0;
  qreal m_keyboard = 0;
};
