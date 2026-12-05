#include "IconPaths.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

namespace {

constexpr auto IconsResource = ":/qt/qml/Amq/assets/icons/icons.json";

}  // namespace

IconPaths::IconPaths(QObject *parent) : QObject(parent) {
  QFile file(QString::fromLatin1(IconsResource));
  if (!file.open(QIODevice::ReadOnly))
    return;
  const QJsonObject icons = QJsonDocument::fromJson(file.readAll()).object();
  for (auto it = icons.begin(); it != icons.end(); ++it)
    m_paths.insert(it.key(), it.value().toString());
}

QString IconPaths::path(const QString &name) const {
  return m_paths.value(name);
}
