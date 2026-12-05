#pragma once

#include <QString>

// A color for each team that stays easy to tell apart even with twenty teams or more. Hues step by the golden angle,
// so neighbours never look alike, and the lightness alternates to separate the ones that still come close. The
// starting hue is random per game, so teams don't always get the same colors.
class TeamPalette {
public:
  explicit TeamPalette(double startHue = 0) : m_startHue(startHue) {}

  static TeamPalette random();

  // team is 1-based; the result is "#rrggbb".
  QString colorFor(int team) const;

private:
  double m_startHue;
};
