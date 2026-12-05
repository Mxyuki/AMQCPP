#include "HostPresets.h"

#include <QJsonArray>
#include <QJsonDocument>

#include <algorithm>

namespace {

constexpr auto PresetsKey = "presets";
constexpr auto LastKey = "last";
constexpr auto NameKey = "name";
constexpr auto SettingsKey = "settings";
constexpr auto PasswordKey = "password";

}  // namespace

HostPresets HostPresets::fromJson(const QByteArray &json) {
  const QJsonObject root = QJsonDocument::fromJson(json).object();
  HostPresets presets;
  for (const QJsonValue &entry : root.value(PresetsKey).toArray()) {
    const QJsonObject preset = entry.toObject();
    presets.m_presets.append({preset.value(NameKey).toString(), preset.value(SettingsKey).toObject()});
  }
  if (root.contains(LastKey))
    presets.m_last = root.value(LastKey).toObject();
  return presets;
}

QByteArray HostPresets::toJson() const {
  QJsonArray list;
  for (const Preset &preset : m_presets)
    list.append(QJsonObject{{NameKey, preset.name}, {SettingsKey, preset.settings}});
  QJsonObject root{{PresetsKey, list}};
  if (m_last)
    root.insert(LastKey, *m_last);
  return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

QStringList HostPresets::names() const {
  QStringList result;
  for (const Preset &preset : m_presets)
    result.append(preset.name);
  return result;
}

std::optional<QJsonObject> HostPresets::find(const QString &name) const {
  for (const Preset &preset : m_presets) {
    if (preset.name == name)
      return preset.settings;
  }
  return std::nullopt;
}

void HostPresets::save(const QString &name, const QJsonObject &settings) {
  remove(name);
  m_presets.prepend({name, withoutPassword(settings)});
  if (m_presets.size() > MaxPresets)
    m_presets.removeLast();
}

void HostPresets::remove(const QString &name) {
  m_presets.erase(std::remove_if(m_presets.begin(), m_presets.end(),
                                 [&](const Preset &preset) { return preset.name == name; }),
                  m_presets.end());
}

void HostPresets::setLast(const QJsonObject &settings) {
  m_last = withoutPassword(settings);
}

QJsonObject HostPresets::withoutPassword(QJsonObject settings) {
  settings.remove(PasswordKey);
  return settings;
}
