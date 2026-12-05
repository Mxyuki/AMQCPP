#include "ParticipantModel.h"

#include <algorithm>
#include <utility>

int ParticipantModel::rowCount(const QModelIndex &parent) const {
  return parent.isValid() ? 0 : static_cast<int>(m_people.size());
}

QVariant ParticipantModel::data(const QModelIndex &index, int role) const {
  if (!index.isValid() || index.row() >= m_people.size())
    return {};
  const Lobby::Participant &person = m_people.at(index.row());
  switch (role) {
    case NameRole: return person.name;
    case LevelRole: return person.level;
    case ReadyRole: return person.ready;
    case HostRole: return person.name == m_hostName;
    case SelfRole: return person.name == m_selfName;
    case AvatarUrlRole: return person.avatar.headUrl();
    case TeamRole: return person.team;
    case TeamColorRole: return m_palette.colorFor(person.team);
    default: return {};
  }
}

QHash<int, QByteArray> ParticipantModel::roleNames() const {
  return {{NameRole, "name"},       {LevelRole, "level"},   {ReadyRole, "ready"},
          {HostRole, "isHost"},     {SelfRole, "isSelf"},   {AvatarUrlRole, "avatarUrl"},
          {TeamRole, "team"},       {TeamColorRole, "teamColor"}};
}

void ParticipantModel::setParticipants(const QList<Lobby::Participant> &people, const QString &hostName,
                                       const QString &selfName, const TeamPalette &palette) {
  beginResetModel();
  m_people = people;
  m_hostName = hostName;
  m_selfName = selfName;
  m_palette = palette;
  const auto order = [&](const Lobby::Participant &person) {
    constexpr int NoTeam = 1 << 20;
    return std::make_pair(person.team > 0 ? person.team : NoTeam, person.name == hostName ? 0 : 1);
  };
  std::stable_sort(m_people.begin(), m_people.end(),
                   [&](const Lobby::Participant &left, const Lobby::Participant &right) { return order(left) < order(right); });
  endResetModel();
}
