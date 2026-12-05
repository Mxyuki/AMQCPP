#pragma once

#include <QAbstractListModel>
#include <QDateTime>
#include <QList>

class EventLogModel : public QAbstractListModel {
  Q_OBJECT

public:
  enum Role { TimeRole = Qt::UserRole + 1, NameRole, PayloadRole };

  explicit EventLogModel(QObject *parent = nullptr);

  int rowCount(const QModelIndex &parent = {}) const override;
  QVariant data(const QModelIndex &index, int role) const override;
  QHash<int, QByteArray> roleNames() const override;

  void append(const QString &name, const QString &payload);
  void clear();

private:
  struct Entry {
    QDateTime time;
    QString name;
    QString payload;
  };

  QList<Entry> m_entries;
};
