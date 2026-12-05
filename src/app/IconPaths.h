#pragma once

#include <QHash>
#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

// The kit's line icons as SVG path data (24 units square), drawn by RuIcon as shapes so they take any color
// without a shader effect, which some phones' GPUs render black.
class IconPaths : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_SINGLETON

public:
  explicit IconPaths(QObject *parent = nullptr);

  Q_INVOKABLE QString path(const QString &name) const;

private:
  QHash<QString, QString> m_paths;
};
