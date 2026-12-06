#pragma once

#include <QJsonObject>
#include <QString>

#include <optional>

// AMQ's room settings codes, the short text its host window copies and loads ("Load/Save settings code"). A code
// starts with its schema version; each setting follows in the schema's order as base-36 digits of a fixed width.
// Every version AMQ has used can be read; codes are written in the newest one. A code holds no room name, privacy,
// password or game mode.
namespace SettingCode {

// The code of a room's complete settings, or an empty string when a value doesn't fit its width.
QString encode(const QJsonObject &settings);
// The settings a code stands for, as AMQ's newest version would hold them; nothing when it isn't a code.
std::optional<QJsonObject> decode(const QString &code);

}  // namespace SettingCode
