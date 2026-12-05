#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

// The socket commands the AMQ client can send, with the data fields each one takes.
class CommandCatalog {
public:
  enum class Kind { Text, Number, Boolean, Json, Auto };

  struct Field {
    QString name;
    Kind kind = Kind::Text;
    bool required = false;
  };

  struct Command {
    QString type;
    QString name;
    QList<Field> fields;
    bool rawData = false;
  };

  struct Payload {
    QJsonObject data;
    QVariantMap errors;

    bool isValid() const { return errors.isEmpty(); }
  };

  static CommandCatalog fromJson(const QByteArray &json);

  const QList<Command> &commands() const { return m_commands; }
  const Command *find(const QString &type, const QString &name) const;
  QVariantList toVariantList() const;

  static Payload buildPayload(const Command &command, const QVariantMap &values);

private:
  QList<Command> m_commands;
};
