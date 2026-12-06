#pragma once

#include <QList>

// The pages of a quiz shown as full avatars, a few seats a page.
namespace SeatPages {

struct Seat {
  int playerId = -1;
  // 0 for a player without a team.
  int team = 0;
  int score = 0;
};

// Splits the seats into pages of at most perPage, in order of the teams' standing (best first), each team whole on
// one page when it fits. When a team doesn't fit the page, a team level with it on points that fits takes its
// place; a team bigger than a page fills pages of its own. Without teams the seats keep their order.
QList<QList<int>> split(const QList<Seat> &seats, int perPage);

}  // namespace SeatPages
