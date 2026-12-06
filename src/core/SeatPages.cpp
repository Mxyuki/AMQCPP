#include "SeatPages.h"

#include <algorithm>

namespace {

struct Team {
  QList<int> players;
  int score = 0;
};

QList<Team> teamsOf(const QList<SeatPages::Seat> &seats) {
  QList<Team> teams;
  QList<int> numbers;
  for (const SeatPages::Seat &seat : seats) {
    const qsizetype index = seat.team > 0 ? numbers.indexOf(seat.team) : -1;
    if (index < 0) {
      teams.append({{seat.playerId}, seat.score});
      numbers.append(seat.team > 0 ? seat.team : 0);
      continue;
    }
    teams[index].players.append(seat.playerId);
    teams[index].score = std::max(teams[index].score, seat.score);
  }
  std::stable_sort(teams.begin(), teams.end(), [](const Team &left, const Team &right) {
    return left.score > right.score;
  });
  return teams;
}

QList<QList<int>> chunks(const QList<int> &players, int size) {
  QList<QList<int>> pages;
  for (qsizetype start = 0; start < players.size(); start += size)
    pages.append(players.mid(start, size));
  return pages;
}

}  // namespace

namespace SeatPages {

QList<QList<int>> split(const QList<Seat> &seats, int perPage) {
  if (perPage <= 0 || seats.isEmpty())
    return {};
  const bool teamed = std::any_of(seats.begin(), seats.end(), [](const Seat &seat) { return seat.team > 0; });
  if (!teamed) {
    QList<int> players;
    for (const Seat &seat : seats)
      players.append(seat.playerId);
    return chunks(players, perPage);
  }

  QList<Team> waiting = teamsOf(seats);
  QList<QList<int>> pages;
  QList<int> page;
  const auto closePage = [&] {
    if (!page.isEmpty())
      pages.append(page);
    page.clear();
  };
  while (!waiting.isEmpty()) {
    const Team next = waiting.first();
    if (next.players.size() > perPage) {
      closePage();
      pages.append(chunks(next.players, perPage));
      waiting.removeFirst();
      continue;
    }
    const qsizetype room = perPage - page.size();
    if (next.players.size() <= room) {
      page.append(next.players);
      waiting.removeFirst();
      continue;
    }
    const auto tied = std::find_if(waiting.begin() + 1, waiting.end(), [&](const Team &team) {
      return team.score == next.score && team.players.size() <= room;
    });
    if (tied != waiting.end()) {
      page.append(tied->players);
      waiting.erase(tied);
      continue;
    }
    closePage();
  }
  closePage();
  return pages;
}

}  // namespace SeatPages
