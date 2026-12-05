#include "TeamPalette.h"

#include <QRandomGenerator>

#include <array>
#include <cmath>

namespace {

constexpr double GoldenRatioConjugate = 0.61803398875;
constexpr double Saturation = 0.72;
constexpr std::array<double, 3> Lightness{0.62, 0.52, 0.72};
constexpr int ColorChannels = 3;
constexpr double MaxChannel = 255.0;

double hueToChannel(double p, double q, double t) {
  if (t < 0)
    t += 1;
  if (t > 1)
    t -= 1;
  if (t < 1.0 / 6)
    return p + (q - p) * 6 * t;
  if (t < 1.0 / 2)
    return q;
  if (t < 2.0 / 3)
    return p + (q - p) * (2.0 / 3 - t) * 6;
  return p;
}

}  // namespace

TeamPalette TeamPalette::random() {
  return TeamPalette(QRandomGenerator::global()->generateDouble());
}

QString TeamPalette::colorFor(int team) const {
  if (team < 1)
    return {};
  double ignored = 0;
  const double hue = std::modf(m_startHue + (team - 1) * GoldenRatioConjugate, &ignored);
  const double lightness = Lightness[static_cast<size_t>((team - 1) % ColorChannels)];
  const double q = lightness < 0.5 ? lightness * (1 + Saturation) : lightness + Saturation - lightness * Saturation;
  const double p = 2 * lightness - q;
  const std::array<double, ColorChannels> channels{hueToChannel(p, q, hue + 1.0 / 3), hueToChannel(p, q, hue),
                                                   hueToChannel(p, q, hue - 1.0 / 3)};
  return QStringLiteral("#%1%2%3")
      .arg(static_cast<int>(std::lround(channels[0] * MaxChannel)), 2, 16, QLatin1Char('0'))
      .arg(static_cast<int>(std::lround(channels[1] * MaxChannel)), 2, 16, QLatin1Char('0'))
      .arg(static_cast<int>(std::lround(channels[2] * MaxChannel)), 2, 16, QLatin1Char('0'));
}
