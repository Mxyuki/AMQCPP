#include "CommandCatalog.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonValue>
#include <QObject>

#include <optional>

namespace {

struct KindName {
  CommandCatalog::Kind kind;
  QLatin1StringView name;
};

constexpr KindName KindNames[] = {
    {CommandCatalog::Kind::Text, QLatin1StringView("text")},
    {CommandCatalog::Kind::Number, QLatin1StringView("number")},
    {CommandCatalog::Kind::Boolean, QLatin1StringView("boolean")},
    {CommandCatalog::Kind::Json, QLatin1StringView("json")},
    {CommandCatalog::Kind::Auto, QLatin1StringView("auto")},
};

CommandCatalog::Kind kindFromName(const QString &name) {
  for (const auto &entry : KindNames) {
    if (entry.name == name)
      return entry.kind;
  }
  return CommandCatalog::Kind::Text;
}

QString kindToName(CommandCatalog::Kind kind) {
  for (const auto &entry : KindNames) {
    if (entry.kind == kind)
      return entry.name;
  }
  return {};
}

QString requiredMessage() {
  return QObject::tr("This field is required.");
}

std::optional<QJsonValue> parseNumber(const QString &text) {
  bool ok = false;
  const double number = text.toDouble(&ok);
  if (!ok)
    return std::nullopt;
  const qint64 whole = static_cast<qint64>(number);
  return whole == number ? QJsonValue(whole) : QJsonValue(number);
}

std::optional<QJsonValue> parseJson(const QString &text) {
  QJsonParseError error;
  const QJsonDocument document = QJsonDocument::fromJson(text.toUtf8(), &error);
  if (error.error != QJsonParseError::NoError)
    return std::nullopt;
  return document.isArray() ? QJsonValue(document.array()) : QJsonValue(document.object());
}

// Auto fields hold whatever the server expects for that command: a number, true/false or plain text.
QJsonValue parseAuto(const QString &text) {
  const QString trimmed = text.trimmed();
  if (const auto number = parseNumber(trimmed))
    return *number;
  if (trimmed == QLatin1String("true") || trimmed == QLatin1String("false"))
    return trimmed == QLatin1String("true");
  return text;
}

std::optional<QJsonValue> parseValue(const CommandCatalog::Field &field, const QVariant &value,
                                     QString &error) {
  if (field.kind == CommandCatalog::Kind::Boolean)
    return value.toBool();

  const QString text = value.toString();
  if (text.trimmed().isEmpty()) {
    if (field.required)
      error = requiredMessage();
    return std::nullopt;
  }

  switch (field.kind) {
    case CommandCatalog::Kind::Number: {
      const auto number = parseNumber(text.trimmed());
      if (!number)
        error = QObject::tr("Enter a number.");
      return number;
    }
    case CommandCatalog::Kind::Json: {
      const auto json = parseJson(text);
      if (!json)
        error = QObject::tr("Enter valid JSON, such as {\"key\": 1} or [1, 2].");
      return json;
    }
    case CommandCatalog::Kind::Auto:
      return parseAuto(text);
    default:
      return QJsonValue(text);
  }
}

CommandCatalog::Field parseField(const QJsonObject &object) {
  return {object.value("name").toString(), kindFromName(object.value("kind").toString()),
          object.value("required").toBool()};
}

CommandCatalog::Command parseCommand(const QJsonObject &object) {
  CommandCatalog::Command command{object.value("type").toString(), object.value("command").toString(), {},
                                  object.value("raw").toBool()};
  for (const QJsonValue &field : object.value("fields").toArray())
    command.fields.append(parseField(field.toObject()));
  return command;
}

QVariantMap fieldToVariant(const CommandCatalog::Field &field) {
  return {{"name", field.name}, {"kind", kindToName(field.kind)}, {"required", field.required}};
}

}  // namespace

CommandCatalog CommandCatalog::fromJson(const QByteArray &json) {
  CommandCatalog catalog;
  const QJsonArray entries = QJsonDocument::fromJson(json).object().value("commands").toArray();
  for (const QJsonValue &entry : entries)
    catalog.m_commands.append(parseCommand(entry.toObject()));
  return catalog;
}

const CommandCatalog::Command *CommandCatalog::find(const QString &type, const QString &name) const {
  for (const Command &command : m_commands) {
    if (command.type == type && command.name == name)
      return &command;
  }
  return nullptr;
}

QVariantList CommandCatalog::toVariantList() const {
  QVariantList list;
  for (const Command &command : m_commands) {
    QVariantList fields;
    for (const Field &field : command.fields)
      fields.append(fieldToVariant(field));
    list.append(QVariantMap{{"type", command.type}, {"command", command.name}, {"fields", fields}});
  }
  return list;
}

CommandCatalog::Payload CommandCatalog::buildPayload(const Command &command, const QVariantMap &values) {
  Payload payload;
  for (const Field &field : command.fields) {
    QString error;
    const auto value = parseValue(field, values.value(field.name), error);
    if (!error.isEmpty()) {
      payload.errors.insert(field.name, error);
      continue;
    }
    if (!value)
      continue;
    const bool isOptionalFalse = field.kind == Kind::Boolean && !field.required && !value->toBool();
    if (isOptionalFalse)
      continue;
    if (command.rawData && value->isObject())
      payload.data = value->toObject();
    else
      payload.data.insert(field.name, *value);
  }
  return payload;
}
