#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

#include <optional>

// Room settings the player saved under a name, and the last ones they played with, so a room is set up in one tap.
// Passwords are never kept.
class HostPresets {
public:
  static constexpr int MaxPresets = 20;

  static HostPresets fromJson(const QByteArray &json);
  QByteArray toJson() const;

  QStringList names() const;
  std::optional<QJsonObject> find(const QString &name) const;
  std::optional<QJsonObject> last() const { return m_last; }

  // Replaces a preset with the same name; the newest comes first.
  void save(const QString &name, const QJsonObject &settings);
  void remove(const QString &name);
  void setLast(const QJsonObject &settings);

private:
  struct Preset {
    QString name;
    QJsonObject settings;
  };

  static QJsonObject withoutPassword(QJsonObject settings);

  QList<Preset> m_presets;
  std::optional<QJsonObject> m_last;
};
