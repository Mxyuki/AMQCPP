#include "AnswerSuggestions.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>

#include <algorithm>

namespace {

constexpr int MinimumSubstringLength = 3;
constexpr int WholePrefixScore = 3;
constexpr int WordPrefixScore = 2;
constexpr int SubstringScore = 1;

// Symbols that look like a letter or digit: they stand in for it. Everything else outside a-z and 0-9 becomes a space.
const QHash<QChar, QChar> &lookAlikes() {
  static const QHash<QChar, QChar> map{
      {QChar(0x00D7), QLatin1Char('x')}, {QChar(0x2715), QLatin1Char('x')}, {QChar(0x2716), QLatin1Char('x')},
      {QChar(0x00B2), QLatin1Char('2')}, {QChar(0x00B3), QLatin1Char('3')}, {QChar(0x00B9), QLatin1Char('1')},
      {QChar(0x00DF), QLatin1Char('b')}, {QChar(0x00E6), QLatin1Char('a')}, {QChar(0x0153), QLatin1Char('e')},
      {QChar(0x00F8), QLatin1Char('o')}, {QChar(0x03A6), QLatin1Char('o')}, {QChar(0x03C6), QLatin1Char('o')},
      {QChar(0x0394), QLatin1Char('a')}, {QChar(0x2200), QLatin1Char('a')}, {QChar(0x0040), QLatin1Char('a')},
      {QChar(0x00A9), QLatin1Char('c')}, {QChar(0x00D0), QLatin1Char('d')}, {QChar(0x00F0), QLatin1Char('d')},
      {QChar(0x0142), QLatin1Char('l')}, {QChar(0x2113), QLatin1Char('l')}, {QChar(0x03B1), QLatin1Char('a')},
      {QChar(0x03B2), QLatin1Char('b')}, {QChar(0x00FE), QLatin1Char('p')}, {QChar(0x03C0), QLatin1Char('n')},
  };
  return map;
}

bool isPlain(QChar c) {
  return (c >= QLatin1Char('a') && c <= QLatin1Char('z')) || (c >= QLatin1Char('0') && c <= QLatin1Char('9'));
}

// The server's long vowels: "ou" and "oo" are the same sound as "ō", so the typed forms are folded together.
QString foldLongVowels(QString text) {
  text.replace(QLatin1String("ou"), QLatin1String("o"));
  text.replace(QLatin1String("oo"), QLatin1String("o"));
  text.replace(QLatin1String("uu"), QLatin1String("u"));
  return text;
}

}  // namespace

QString AnswerSuggestions::normalize(const QString &text) {
  QString out;
  out.reserve(text.size());
  const QString decomposed = text.toLower().normalized(QString::NormalizationForm_KD);
  for (const QChar c : decomposed) {
    if (isPlain(c)) {
      out.append(c);
    } else if (lookAlikes().contains(c)) {
      out.append(lookAlikes().value(c));
    } else if (c.category() == QChar::Mark_NonSpacing) {
      continue;
    } else if (c == QLatin1Char('\'') || c == QChar(0x2019)) {
      continue;
    } else {
      out.append(QLatin1Char(' '));
    }
  }
  return foldLongVowels(out).simplified();
}

AnswerSuggestions::Entry AnswerSuggestions::entryFor(const QString &name) {
  Entry entry;
  entry.name = name;
  entry.normalized = normalize(name);
  entry.words = entry.normalized.split(QLatin1Char(' '), Qt::SkipEmptyParts);
  return entry;
}

void AnswerSuggestions::setNames(const QStringList &names, int version) {
  m_entries.clear();
  m_entries.reserve(names.size());
  for (const QString &name : names)
    m_entries.append(entryFor(name));
  m_version = version;
}

void AnswerSuggestions::applyUpdate(const QStringList &deleted, const QStringList &added, int version) {
  const QSet<QString> removed(deleted.begin(), deleted.end());
  m_entries.erase(std::remove_if(m_entries.begin(), m_entries.end(),
                                 [&](const Entry &entry) { return removed.contains(entry.name); }),
                  m_entries.end());
  for (const QString &name : added)
    m_entries.append(entryFor(name));
  m_version = version;
}

int AnswerSuggestions::score(const Entry &entry, const QStringList &queryWords, const QString &normalizedQuery) const {
  if (entry.normalized.startsWith(normalizedQuery))
    return WholePrefixScore;
  bool allWordPrefixes = true;
  for (const QString &word : queryWords) {
    const bool startsAWord = std::any_of(entry.words.begin(), entry.words.end(),
                                         [&](const QString &candidate) { return candidate.startsWith(word); });
    if (startsAWord)
      continue;
    allWordPrefixes = false;
    if (word.size() < MinimumSubstringLength || !entry.normalized.contains(word))
      return 0;
  }
  return allWordPrefixes ? WordPrefixScore : SubstringScore;
}

QStringList AnswerSuggestions::suggest(const QString &query, int limit) const {
  const QString normalizedQuery = normalize(query);
  if (normalizedQuery.isEmpty())
    return {};
  const QStringList words = normalizedQuery.split(QLatin1Char(' '), Qt::SkipEmptyParts);

  struct Match {
    int score;
    qsizetype length;
    const Entry *entry;
  };
  QList<Match> matches;
  for (const Entry &entry : m_entries) {
    if (const int value = score(entry, words, normalizedQuery))
      matches.append({value, entry.normalized.size(), &entry});
  }
  const qsizetype top = std::min<qsizetype>(limit, matches.size());
  std::partial_sort(matches.begin(), matches.begin() + top, matches.end(), [](const Match &left, const Match &right) {
    return left.score != right.score ? left.score > right.score : left.length < right.length;
  });
  QStringList result;
  for (qsizetype i = 0; i < top; ++i)
    result.append(matches.at(i).entry->name);
  return result;
}

QByteArray AnswerSuggestions::toJson() const {
  QJsonArray names;
  for (const Entry &entry : m_entries)
    names.append(entry.name);
  return QJsonDocument(QJsonObject{{"version", m_version}, {"names", names}}).toJson(QJsonDocument::Compact);
}

AnswerSuggestions AnswerSuggestions::fromJson(const QByteArray &json) {
  const QJsonObject object = QJsonDocument::fromJson(json).object();
  QStringList names;
  for (const QJsonValue &name : object.value("names").toArray())
    names.append(name.toString());
  AnswerSuggestions suggestions;
  suggestions.setNames(names, object.value("version").toInt());
  return suggestions;
}
