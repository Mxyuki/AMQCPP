#include "AppSettings.h"

#include <QDir>
#include <QStandardPaths>

namespace {

constexpr auto SettingsFileName = "settings.ini";

}  // namespace

std::unique_ptr<QSettings> appSettings() {
  const QString folder = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
  QDir().mkpath(folder);
  return std::make_unique<QSettings>(QDir(folder).filePath(QString::fromLatin1(SettingsFileName)),
                                     QSettings::IniFormat);
}
