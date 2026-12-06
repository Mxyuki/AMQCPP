#include "DisplaySettings.h"

#include "AppSettings.h"

namespace {

constexpr auto AnimateAvatarsKey = "display/animateAvatars";

}  // namespace

DisplaySettings::DisplaySettings(QObject *parent)
    : QObject(parent), m_animateAvatars(appSettings()->value(QLatin1String(AnimateAvatarsKey), true).toBool()) {}

void DisplaySettings::setAnimateAvatars(bool animate) {
  if (animate == m_animateAvatars)
    return;
  m_animateAvatars = animate;
  appSettings()->setValue(QLatin1String(AnimateAvatarsKey), animate);
  emit animateAvatarsChanged();
}
