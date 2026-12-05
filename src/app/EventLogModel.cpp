#include "EventLogModel.h"

namespace {

constexpr int MaxEntries = 2000;
constexpr int MaxPayloadLength = 2000;

}  // namespace

EventLogModel::EventLogModel(QObject *parent) : QAbstractListModel(parent) {}

int EventLogModel::rowCount(const QModelIndex &parent) const {
  return parent.isValid() ? 0 : static_cast<int>(m_entries.size());
}

QVariant EventLogModel::data(const QModelIndex &index, int role) const {
  if (!index.isValid() || index.row() >= m_entries.size())
    return {};

  const Entry &entry = m_entries.at(index.row());
  switch (role) {
    case TimeRole:
      return entry.time.toString(QStringLiteral("HH:mm:ss"));
    case NameRole:
      return entry.name;
    case PayloadRole:
      return entry.payload;
    default:
      return {};
  }
}

QHash<int, QByteArray> EventLogModel::roleNames() const {
  return {{TimeRole, "time"}, {NameRole, "name"}, {PayloadRole, "payload"}};
}

void EventLogModel::append(const QString &name, const QString &payload) {
  if (m_entries.size() >= MaxEntries) {
    beginRemoveRows({}, 0, 0);
    m_entries.removeFirst();
    endRemoveRows();
  }

  beginInsertRows({}, static_cast<int>(m_entries.size()), static_cast<int>(m_entries.size()));
  m_entries.append({QDateTime::currentDateTime(), name, payload.left(MaxPayloadLength)});
  endInsertRows();
}

void EventLogModel::clear() {
  beginResetModel();
  m_entries.clear();
  endResetModel();
}
