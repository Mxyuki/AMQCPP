#include "HostPresetsController.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

#include "HostSettings.h"
#include "SettingCode.h"

namespace {

constexpr auto PresetsFileName = "presets.json";

QString presetsPath() {
  const QString folder = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
  return QDir(folder).filePath(QString::fromLatin1(PresetsFileName));
}

}  // namespace

HostPresetsController::HostPresetsController(QObject *parent) : QObject(parent) {
  QFile file(presetsPath());
  if (file.open(QIODevice::ReadOnly))
    m_presets = HostPresets::fromJson(file.readAll());
}

QVariantMap HostPresetsController::lastUsed() const {
  const auto last = m_presets.last();
  return last ? HostSettings::fromJson(*last).toVariant() : HostSettings::defaults().toVariant();
}

QString HostPresetsController::code(const QVariantMap &form) const {
  return SettingCode::encode(HostSettings::fromVariant(form, HostSettings::defaults()).toJson());
}

QVariantMap HostPresetsController::fromCode(const QString &code) const {
  const auto settings = SettingCode::decode(code);
  return settings ? HostSettings::fromJson(*settings).toVariant() : QVariantMap();
}

QVariantMap HostPresetsController::load(const QString &name) const {
  const auto settings = m_presets.find(name);
  return settings ? HostSettings::fromJson(*settings).toVariant() : QVariantMap();
}

void HostPresetsController::save(const QString &name, const QVariantMap &form) {
  const QString trimmed = name.trimmed();
  if (trimmed.isEmpty())
    return;
  m_presets.save(trimmed, HostSettings::fromVariant(form, HostSettings::defaults()).toJson());
  store();
  emit changed();
}

void HostPresetsController::remove(const QString &name) {
  m_presets.remove(name);
  store();
  emit changed();
}

void HostPresetsController::rememberLast(const QJsonObject &settings) {
  m_presets.setLast(settings);
  store();
}

void HostPresetsController::store() const {
  QDir().mkpath(QFileInfo(presetsPath()).absolutePath());
  QFile file(presetsPath());
  if (file.open(QIODevice::WriteOnly))
    file.write(m_presets.toJson());
}
