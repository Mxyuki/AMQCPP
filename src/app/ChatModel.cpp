#include "ChatModel.h"

namespace {

constexpr int MaxLines = 300;
constexpr auto TimeFormat = "HH:mm";

}  // namespace

int ChatModel::rowCount(const QModelIndex &parent) const {
  return parent.isValid() ? 0 : static_cast<int>(m_lines.size());
}

QVariant ChatModel::data(const QModelIndex &index, int role) const {
  if (!index.isValid() || index.row() >= m_lines.size())
    return {};
  const Line &line = m_lines.at(index.row());
  switch (role) {
    case SenderRole: return line.sender;
    case TextRole: return line.text;
    case SystemRole: return line.isSystem;
    case OwnRole: return line.isOwn;
    case TimeRole: return line.time.toString(QString::fromLatin1(TimeFormat));
    case TeamRole: return line.isTeam;
    case ColorRole: return line.color;
    default: return {};
  }
}

QHash<int, QByteArray> ChatModel::roleNames() const {
  return {{SenderRole, "sender"}, {TextRole, "text"}, {SystemRole, "isSystem"}, {OwnRole, "isOwn"},
          {TimeRole, "time"},     {TeamRole, "isTeam"}, {ColorRole, "senderColor"}};
}

void ChatModel::append(const QString &sender, const QString &text, bool isOwn, bool isTeam, const QString &color) {
  add({sender, text, false, isOwn, isTeam, color, QTime::currentTime()});
}

void ChatModel::appendNote(const QString &text) {
  add({{}, text, true, false, false, {}, QTime::currentTime()});
}

void ChatModel::clear() {
  beginResetModel();
  m_lines.clear();
  endResetModel();
}

void ChatModel::add(const Line &line) {
  if (m_lines.size() >= MaxLines) {
    beginRemoveRows({}, 0, 0);
    m_lines.removeFirst();
    endRemoveRows();
  }
  beginInsertRows({}, static_cast<int>(m_lines.size()), static_cast<int>(m_lines.size()));
  m_lines.append(line);
  endInsertRows();
}
