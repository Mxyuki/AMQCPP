#include "AppLanguage.h"

#include <QCoreApplication>
#include <QLocale>

#include "AppSettings.h"

namespace {

constexpr auto LanguageKey = "language";
constexpr auto TranslationName = "amqclient";
constexpr auto TranslationDirectory = ":/i18n";
// English needs its file too, for its plural forms.
constexpr auto FallbackLanguage = "en";

QString fileFor(const QString &language) {
  return QString::fromLatin1(TranslationName) + QLatin1Char('_') + language;
}

}  // namespace

AppLanguage *AppLanguage::instance() {
  static AppLanguage *language = [] {
    auto *created = new AppLanguage;
    created->setParent(qApp);
    return created;
  }();
  return language;
}

AppLanguage *AppLanguage::create(QQmlEngine *, QJSEngine *) {
  QQmlEngine::setObjectOwnership(instance(), QQmlEngine::CppOwnership);
  return instance();
}

void AppLanguage::load(const QString &override) {
  m_language = override.isEmpty() ? appSettings()->value(QLatin1String(LanguageKey)).toString() : override;
  install();
}

void AppLanguage::setLanguage(const QString &language) {
  if (m_language == language)
    return;
  m_language = language;
  appSettings()->setValue(QLatin1String(LanguageKey), language);
  install();
  if (m_engine)
    m_engine->retranslate();
  emit languageChanged();
}

void AppLanguage::install() {
  // Dates and times (the ranked schedule) follow the language picked, not only the words.
  QLocale::setDefault(m_language.isEmpty() ? QLocale::system() : QLocale(m_language));
  const QString directory = QString::fromLatin1(TranslationDirectory);
  QCoreApplication::removeTranslator(&m_translator);
  const bool loaded = m_language.isEmpty()
                          ? m_translator.load(QLocale(), QString::fromLatin1(TranslationName), QStringLiteral("_"),
                                              directory)
                          : m_translator.load(fileFor(m_language), directory);
  if (loaded || m_translator.load(fileFor(QString::fromLatin1(FallbackLanguage)), directory))
    QCoreApplication::installTranslator(&m_translator);
}
