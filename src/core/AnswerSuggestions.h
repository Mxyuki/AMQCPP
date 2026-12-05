#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>

// The anime names the quiz accepts, searchable the way a phone keyboard needs: "Spy Family" and "Spy x Family" both
// find "Spy × Family". Accents fold to plain letters, look-alike symbols become the letter they resemble (× is x, ²
// is 2) and every other symbol counts as a space.
class AnswerSuggestions {
public:
  static QString normalize(const QString &text);

  int version() const { return m_version; }
  bool isEmpty() const { return m_entries.isEmpty(); }
  qsizetype size() const { return m_entries.size(); }

  void setNames(const QStringList &names, int version);
  void applyUpdate(const QStringList &deleted, const QStringList &added, int version);

  // The best matches first: whole-title prefixes, then titles with a word starting with each typed word, then the rest.
  QStringList suggest(const QString &query, int limit) const;

  QByteArray toJson() const;
  static AnswerSuggestions fromJson(const QByteArray &json);

private:
  struct Entry {
    QString name;
    QString normalized;
    QStringList words;
  };

  static Entry entryFor(const QString &name);
  int score(const Entry &entry, const QStringList &queryWords, const QString &normalizedQuery) const;

  QList<Entry> m_entries;
  int m_version = 0;
};
