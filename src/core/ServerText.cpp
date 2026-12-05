#include "ServerText.h"

#include <QJsonDocument>
#include <QJsonValue>
#include <QRegularExpression>

namespace {

constexpr QChar KeySeparator = QLatin1Char('.');
constexpr QChar MarkerEdge = QLatin1Char('_');

void flatten(const QJsonObject &object, const QString &prefix, QHash<QString, QString> &strings) {
  for (auto it = object.begin(); it != object.end(); ++it) {
    const QString key = prefix.isEmpty() ? it.key() : prefix + KeySeparator + it.key();
    if (it->isObject())
      flatten(it->toObject(), key, strings);
    else if (it->isString())
      strings.insert(key, it->toString());
  }
}

// AMQ wraps parts of a sentence in markers such as _BOLD_ … _BOLD_ for its HTML; plain text drops them.
QString withoutMarkers(QString text) {
  static const QRegularExpression marker(QStringLiteral("_[A-Z0-9]+_"));
  return text.remove(marker).simplified();
}

}  // namespace

ServerText ServerText::fromJson(const QByteArray &json) {
  ServerText text;
  flatten(QJsonDocument::fromJson(json).object(), {}, text.m_strings);
  return text;
}

QString ServerText::translate(const QString &key, const QJsonObject &parameters) const {
  const auto found = m_strings.constFind(key);
  if (found == m_strings.constEnd())
    return key;
  QString text = *found;
  for (auto it = parameters.begin(); it != parameters.end(); ++it) {
    const QString value = it->isDouble() ? QString::number(it->toDouble()) : it->toString();
    text.replace(MarkerEdge + it.key().toUpper() + MarkerEdge, value);
  }
  return withoutMarkers(text);
}
