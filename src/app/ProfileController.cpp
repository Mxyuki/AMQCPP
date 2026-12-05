#include "ProfileController.h"

#include "PlayerProfile.h"

namespace {

constexpr auto SocialType = "social";
constexpr auto ProfileMessage = "player profile";
constexpr int TimeoutMs = 8000;

}  // namespace

ProfileController::ProfileController(QObject *parent) : QObject(parent) {
  m_timeout.setSingleShot(true);
  m_timeout.setInterval(TimeoutMs);
  connect(&m_timeout, &QTimer::timeout, this, [this] {
    fail(tr("Profile unavailable."));
  });
}

void ProfileController::load(const QString &playerName) {
  m_profile.clear();
  m_error.clear();
  m_loading = true;
  m_timeout.start();
  emit changed();
  emit commandRequested(QString::fromLatin1(SocialType), QString::fromLatin1(ProfileMessage), {{"name", playerName}});
}

void ProfileController::handleCommand(const QString &name, const QJsonValue &data) {
  if (name != QLatin1String(ProfileMessage) || !m_loading)
    return;
  const QJsonObject payload = data.toObject();
  if (payload.contains("error")) {
    fail(tr("This profile couldn't be opened."));
    return;
  }
  m_timeout.stop();
  m_loading = false;
  m_profile = PlayerProfile::fromJson(payload).toVariantMap();
  emit changed();
}

void ProfileController::reset() {
  m_timeout.stop();
  m_loading = false;
  m_error.clear();
  m_profile.clear();
  emit changed();
}

void ProfileController::fail(const QString &error) {
  m_timeout.stop();
  m_loading = false;
  m_error = error;
  emit changed();
}
