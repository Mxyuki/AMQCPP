#pragma once

#include <QByteArray>
#include <QHash>
#include <QJsonObject>
#include <QString>

// The server writes its alerts and errors as keys into AMQ's English strings ("game_settings.alerts.…"). This turns
// them back into sentences. Unknown keys come back unchanged, since the server sometimes sends plain text.
class ServerText {
public:
  static ServerText fromJson(const QByteArray &json);

  bool isEmpty() const { return m_strings.isEmpty(); }
  QString translate(const QString &key, const QJsonObject &parameters = {}) const;

private:
  QHash<QString, QString> m_strings;
};
