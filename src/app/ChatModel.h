#pragma once

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

#include <QList>
#include <QString>
#include <QTime>

// The chat of the current room: what people said, and short notes such as who joined. Team messages carry the color
// of their team.
class ChatModel : public QAbstractListModel {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")

public:
  enum Role { SenderRole = Qt::UserRole + 1, TextRole, SystemRole, OwnRole, TimeRole, TeamRole, ColorRole };

  using QAbstractListModel::QAbstractListModel;

  int rowCount(const QModelIndex &parent = {}) const override;
  QVariant data(const QModelIndex &index, int role) const override;
  QHash<int, QByteArray> roleNames() const override;

  void append(const QString &sender, const QString &text, bool isOwn, bool isTeam = false, const QString &color = {});
  void appendNote(const QString &text);
  void clear();

private:
  struct Line {
    QString sender;
    QString text;
    bool isSystem = false;
    bool isOwn = false;
    bool isTeam = false;
    QString color;
    QTime time;
  };

  void add(const Line &line);

  QList<Line> m_lines;
};
