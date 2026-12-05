#pragma once

#include <QObject>
#include <QPointer>
#include <QQmlEngine>
#include <QTranslator>
#include <QtQml/qqmlregistration.h>

// The language the app speaks: the system's, or the one picked in the settings. A new choice retranslates every
// text on screen at once and is remembered on the device.
class AppLanguage : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_SINGLETON
  Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)

public:
  static AppLanguage *instance();
  static AppLanguage *create(QQmlEngine *, QJSEngine *);

  // Installs the saved language, or this one for this run only when it is not empty.
  void load(const QString &override = {});
  // The engine whose texts follow a change of language.
  void attach(QQmlEngine *engine) { m_engine = engine; }

  // A language code (en, fr, ja), or empty for the system's language.
  QString language() const { return m_language; }
  void setLanguage(const QString &language);

signals:
  void languageChanged();

private:
  AppLanguage() = default;

  void install();

  QTranslator m_translator;
  QPointer<QQmlEngine> m_engine;
  QString m_language;
};
