#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

#include <QJsonObject>
#include <QStringList>
#include <QVariantMap>

#include "HostPresets.h"

// Saved room settings for the host window, and the last settings played, kept in a file on this device.
class HostPresetsController : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(QStringList names READ names NOTIFY changed)

public:
  explicit HostPresetsController(QObject *parent = nullptr);

  QStringList names() const { return m_presets.names(); }

  // The form to open the host window with: the last settings played, or AMQ's defaults.
  Q_INVOKABLE QVariantMap lastUsed() const;
  Q_INVOKABLE QVariantMap load(const QString &name) const;
  Q_INVOKABLE void save(const QString &name, const QVariantMap &form);
  Q_INVOKABLE void remove(const QString &name);
  // AMQ's settings code for the form, empty when a value doesn't fit; and the form a code stands for, empty when the
  // text isn't a code.
  Q_INVOKABLE QString code(const QVariantMap &form) const;
  Q_INVOKABLE QVariantMap fromCode(const QString &code) const;

  void rememberLast(const QJsonObject &settings);

signals:
  void changed();

private:
  void store() const;

  HostPresets m_presets;
};
