#include "QuizPlayerModel.h"

#include <algorithm>

int QuizPlayerModel::rowCount(const QModelIndex &parent) const {
  return parent.isValid() ? 0 : static_cast<int>(m_players.size());
}

QVariant QuizPlayerModel::data(const QModelIndex &index, int role) const {
  if (!index.isValid() || index.row() >= m_players.size())
    return {};
  const Quiz::Player &player = m_players.at(index.row());
  switch (role) {
    case NameRole: return player.name;
    case LevelRole: return player.level;
    case AvatarUrlRole: return player.avatar.headUrl();
    case ScoreRole: return player.score;
    case AnsweredRole: return player.answered;
    case AnswerShownRole: return player.answerShown;
    case AnswerRole: return player.answer;
    case ResultKnownRole: return player.resultKnown;
    case CorrectRole: return player.correct;
    case SelfRole: return player.name == m_selfName;
    case InGameRole: return player.inGame;
    case TeamRole: return player.team;
    case TeamColorRole: return m_palette.colorFor(player.team);
    case GroupRole: return player.group;
    case LastAnswerRole: return player.lastAnswer;
    case LastKnownRole: return player.lastKnown;
    case LastCorrectRole: return player.lastCorrect;
    case FriendRole: return m_friends.contains(player.name);
    default: return {};
  }
}

QHash<int, QByteArray> QuizPlayerModel::roleNames() const {
  return {{NameRole, "name"},
          {LevelRole, "level"},
          {AvatarUrlRole, "avatarUrl"},
          {ScoreRole, "score"},
          {AnsweredRole, "answered"},
          {AnswerShownRole, "answerShown"},
          {AnswerRole, "answer"},
          {ResultKnownRole, "resultKnown"},
          {CorrectRole, "correct"},
          {SelfRole, "isSelf"},
          {InGameRole, "inGame"},
          {TeamRole, "team"},
          {TeamColorRole, "teamColor"},
          {GroupRole, "group"},
          {LastAnswerRole, "lastAnswer"},
          {LastKnownRole, "lastKnown"},
          {LastCorrectRole, "lastCorrect"},
          {FriendRole, "isFriend"}};
}

// Your own team comes first, then the other teams in order, then the players without a team.
void QuizPlayerModel::setPlayers(const QList<Quiz::Player> &unsorted, const QString &selfName,
                                 const TeamPalette &palette) {
  m_selfName = selfName;
  m_palette = palette;
  int selfTeam = 0;
  for (const Quiz::Player &player : unsorted) {
    if (player.name == selfName)
      selfTeam = player.team;
  }
  constexpr int NoTeam = 1 << 20;
  QList<Quiz::Player> players = unsorted;
  std::stable_sort(players.begin(), players.end(), [&](const Quiz::Player &left, const Quiz::Player &right) {
    const auto rank = [&](const Quiz::Player &player) {
      if (player.team <= 0)
        return NoTeam;
      return player.team == selfTeam ? 0 : player.team;
    };
    return rank(left) < rank(right);
  });
  if (sameLineup(players)) {
    m_players = players;
    if (!m_players.isEmpty())
      emit dataChanged(index(0), index(static_cast<int>(m_players.size()) - 1));
    return;
  }
  beginResetModel();
  m_players = players;
  endResetModel();
}

void QuizPlayerModel::setFriends(const QSet<QString> &names) {
  if (names == m_friends)
    return;
  m_friends = names;
  if (!m_players.isEmpty())
    emit dataChanged(index(0), index(static_cast<int>(m_players.size()) - 1), {FriendRole});
}

bool QuizPlayerModel::sameLineup(const QList<Quiz::Player> &players) const {
  if (players.size() != m_players.size())
    return false;
  for (qsizetype i = 0; i < players.size(); ++i) {
    if (players.at(i).id != m_players.at(i).id)
      return false;
  }
  return true;
}
