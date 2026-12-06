#include "AvatarController.h"

#include "CdnImage.h"

namespace {

constexpr auto AvatarType = "avatar";
constexpr auto LoginComplete = "login complete";
constexpr auto QuizXpCreditGain = "quiz xp credit gain";
constexpr auto UseAvatar = "use avatar";
constexpr auto NewFavorite = "new favorite avatar";
constexpr auto RemoveFavorite = "remove favorite avatar";
constexpr auto SetResonanceTarget = "set resonance target";
constexpr auto TicketRoll = "ticket roll";
constexpr auto TicketRollResult = "ticket roll result";
constexpr auto TicketRollError = "ticket roll error";
constexpr int PortraitSize = 250;
constexpr int DialogPictureSize = 500;
constexpr int RewardPictureSize = 350;
constexpr int BackgroundSize = 400;
constexpr int BadgeSize = 100;
constexpr int TicketSize = 250;
constexpr int EmoteSize = 150;

QJsonObject avatarPart(int avatarId, int colorId) {
  return {{"avatarId", avatarId}, {"colorId", colorId}};
}

QString tierName(int tier) {
  switch (tier) {
    case AvatarSkin::Common: return QObject::tr("Common");
    case AvatarSkin::Rare: return QObject::tr("Rare");
    case AvatarSkin::Epic: return QObject::tr("Epic");
    case AvatarSkin::Legendary: return QObject::tr("Legendary");
    default: return {};
  }
}

}  // namespace

AvatarController::AvatarController(QObject *parent) : QObject(parent), m_skins(m_catalog) {}

void AvatarController::handleCommand(const QString &name, const QJsonValue &data, bool selfReward) {
  const QJsonObject fields = data.toObject();
  if (name == QLatin1String(LoginComplete)) {
    readLogin(fields);
    return;
  }
  if (name == QLatin1String(QuizXpCreditGain) && !selfReward)
    return;
  if (name == QLatin1String(UseAvatar)) {
    receiveWear(fields);
    return;
  }
  if (name == QLatin1String(TicketRollError)) {
    setRolling(false);
    setStatus(tr("Roll failed."));
    return;
  }
  if (m_progress.apply(name, fields))
    emit progressChanged();
  if (name == QLatin1String(TicketRollResult))
    receiveRoll(fields);
  if (!m_catalog.apply(name, fields))
    return;
  if (name == QLatin1String(SetResonanceTarget) && !fields.value("succ").toBool())
    setStatus(tr("Target not set."));
  m_skins.refreshMarks();
  emit catalogChanged();
  emit resonanceChanged();
}

void AvatarController::readLogin(const QJsonObject &login) {
  m_progress = PlayerProgress::fromLogin(login);
  m_catalog = AvatarCatalog::fromLogin(login);
  readWorn(login.value("avatar").toObject());
  m_skins.refresh();
  emit progressChanged();
  emit catalogChanged();
  emit resonanceChanged();
}

void AvatarController::readWorn(const QJsonObject &current) {
  const QJsonObject avatar = current.value("avatar").toObject();
  const QJsonObject background = current.value("background").toObject();
  m_avatar = Avatar::fromJson(avatar);
  m_wornAvatarId = avatar.value("avatarId").toInt();
  m_wornColorId = avatar.value("colorId").toInt();
  m_wornBackground = background.value("backgroundVert").toString();
  m_frontDecorationId = current.value("frontDecorationId");
  m_backDecorationId = current.value("backDecorationId");
  emit avatarChanged();
}

void AvatarController::receiveWear(const QJsonObject &reply) {
  if (!reply.value("succ").toBool()) {
    setStatus(tr("Avatar not changed."));
    return;
  }
  readWorn(reply.value("currentAvatar").toObject());
}

QUrl AvatarController::portrait() const {
  if (!m_avatar.isValid() || m_avatar.pictureColor().isEmpty())
    return {};
  return CdnImage::pose(m_avatar, CdnImage::Pose::Base, PortraitSize);
}

QUrl AvatarController::portraitBackground() const {
  return m_wornBackground.isEmpty() ? QUrl() : CdnImage::background(m_wornBackground, BackgroundSize);
}

QString AvatarController::wornTitle() const {
  const AvatarSkin *worn = m_catalog.find(m_wornAvatarId, m_wornColorId);
  return worn ? worn->outfitTitle() : m_avatar.avatarName;
}

QVariantMap AvatarController::skin(int avatarId, int colorId) const {
  const AvatarSkin *found = m_catalog.find(avatarId, colorId);
  if (!found)
    return {};
  const AvatarSkin &skin = *found;
  const Resonance &resonance = m_catalog.resonance();
  return {{"avatarId", avatarId},
          {"colorId", colorId},
          {"title", skin.outfitTitle()},
          {"colorName", skin.look.colorName},
          {"tier", skin.tier},
          {"tierName", tierName(skin.tier)},
          {"world", skin.world},
          {"notePrice", skin.notePrice},
          {"picture", CdnImage::pose(skin.look, CdnImage::Pose::Base, DialogPictureSize)},
          {"sizeModifier", skin.look.sizeModifier},
          {"background", CdnImage::background(skin.backgroundFile, BackgroundSize)},
          {"badge", CdnImage::badge(skin.badgeFile, BadgeSize)},
          {"active", skin.active},
          {"limited", skin.limited},
          {"owned", m_catalog.owns(avatarId, colorId)},
          {"favorite", m_catalog.isFavorite(avatarId, colorId)},
          {"worn", avatarId == m_wornAvatarId && colorId == m_wornColorId},
          {"canTarget", m_catalog.canTarget(skin) && skin.active},
          {"isTarget", resonance.avatarId == avatarId && resonance.colorId == colorId}};
}

void AvatarController::wear(int avatarId, int colorId) {
  if (!m_catalog.owns(avatarId, colorId))
    return;
  QJsonObject avatar = avatarPart(avatarId, colorId);
  avatar.insert("optionActive", true);
  emit commandRequested(AvatarType, UseAvatar,
                        {{"avatar", avatar},
                         {"background", avatarPart(avatarId, colorId)},
                         {"frontDecorationId", m_frontDecorationId},
                         {"backDecorationId", m_backDecorationId}});
}

void AvatarController::toggleFavorite(int avatarId, int colorId) {
  const int favoriteId = m_catalog.favoriteId(avatarId, colorId);
  if (favoriteId != 0) {
    emit commandRequested(AvatarType, RemoveFavorite, {{"favoriteId", favoriteId}});
    return;
  }
  if (!m_catalog.owns(avatarId, colorId))
    return;
  QJsonObject avatar = avatarPart(avatarId, colorId);
  avatar.insert("optionActive", true);
  emit commandRequested(AvatarType, NewFavorite, {{"avatar", avatar}, {"background", avatarPart(avatarId, colorId)}});
}

void AvatarController::setResonanceTarget(int avatarId, int colorId) {
  const AvatarSkin *skin = m_catalog.find(avatarId, colorId);
  if (!skin || !m_catalog.canTarget(*skin))
    return;
  emit commandRequested(AvatarType, SetResonanceTarget, avatarPart(avatarId, colorId));
}

QVariantMap AvatarController::resonance() const {
  const Resonance &state = m_catalog.resonance();
  QVariantMap map{{"hasTarget", state.hasTarget()},
                  {"points", state.points},
                  {"target", state.target},
                  {"limit", Resonance::MaxPointsWithoutTarget}};
  if (!state.hasTarget())
    return map;
  const int rolls = state.rollsLeft(false);
  const int tokenRolls = state.rollsLeft(true);
  const auto levelsFor = [this](int rollCount) {
    return TicketEconomy::levelsToEarn(m_progress.level, rollCount * TicketEconomy::RollPrice - m_progress.tickets);
  };
  map.insert("rolls", rolls);
  map.insert("tokenRolls", tokenRolls);
  map.insert("levels", levelsFor(rolls));
  map.insert("tokenLevels", levelsFor(tokenRolls));
  map.insert("tokensMissing", qMax(0, tokenRolls * TicketEconomy::TokensPerRoll - m_progress.avatarTokens));
  if (const AvatarSkin *skin = m_catalog.find(state.avatarId, state.colorId)) {
    map.insert("avatarId", skin->avatarId);
    map.insert("colorId", skin->colorId);
    map.insert("title", skin->outfitTitle());
    map.insert("colorName", skin->look.colorName);
    map.insert("tier", skin->tier);
    map.insert("picture", CdnImage::pose(skin->look, CdnImage::Pose::Base, PortraitSize));
    map.insert("sizeModifier", skin->look.sizeModifier);
    map.insert("background", CdnImage::background(skin->backgroundFile, BackgroundSize));
  }
  return map;
}

QVariantList AvatarController::rollTargets() const {
  QVariantList targets;
  for (const RollTarget &target : m_catalog.rollTargets())
    targets.append(QVariantMap{{"id", target.id}, {"name", target.name},
                               {"badge", CdnImage::badge(target.badgeFile, BadgeSize)}});
  return targets;
}

bool AvatarController::canRoll(int amount, int targetId) const {
  if (m_rolling || (amount != SingleRoll && amount != TenRoll))
    return false;
  if (m_progress.tickets < amount * TicketEconomy::RollPrice)
    return false;
  return targetId <= 0 || m_progress.avatarTokens >= amount * TicketEconomy::TokensPerRoll;
}

void AvatarController::roll(int amount, int targetId) {
  if (!canRoll(amount, targetId))
    return;
  QJsonObject data{{"amount", amount}};
  if (targetId > 0)
    data.insert("rollTarget", targetId);
  setStatus({});
  setRolling(true);
  emit commandRequested(AvatarType, TicketRoll, data);
}

void AvatarController::receiveRoll(const QJsonObject &result) {
  QVariantList rewards;
  for (const QJsonValue &value : result.value("rewardList").toArray()) {
    const RollReward reward = RollReward::fromJson(value.toObject());
    if (reward.avatarId > 0 && reward.colorId > 0)
      m_catalog.markOwned(reward.avatarId, reward.colorId);
    rewards.append(rewardMap(reward));
  }
  emit rolled(rewards);
  setRolling(false);
}

QVariantMap AvatarController::rewardMap(const RollReward &reward) const {
  QUrl picture;
  QUrl background;
  QString kind;
  switch (reward.kind) {
    case RollReward::Kind::Avatar:
    case RollReward::Kind::Color:
      kind = reward.kind == RollReward::Kind::Avatar ? tr("Skin") : tr("Color");
      picture = CdnImage::pose(reward.look, CdnImage::Pose::Base, RewardPictureSize);
      if (!reward.backgroundFile.isEmpty())
        background = CdnImage::background(reward.backgroundFile, BackgroundSize);
      break;
    case RollReward::Kind::Background:
      kind = tr("Background");
      background = CdnImage::background(reward.pictureFile, BackgroundSize);
      break;
    case RollReward::Kind::Decoration:
      kind = tr("Decoration");
      picture = CdnImage::decoration(reward.pictureFile);
      break;
    case RollReward::Kind::Emote:
      kind = tr("Emote");
      picture = CdnImage::emote(reward.pictureFile, EmoteSize);
      break;
  }
  return {{"kind", kind},
          {"title", reward.title},
          {"subtitle", reward.subtitle},
          {"tier", reward.tier},
          {"tierName", tierName(reward.tier)},
          {"rhythm", reward.rhythm},
          {"picture", picture},
          {"avatarPicture", !reward.look.avatarName.isEmpty()},
          {"sizeModifier", reward.look.sizeModifier},
          {"background", background},
          {"ticket", CdnImage::ticket(reward.tier, TicketSize)}};
}

void AvatarController::setRolling(bool rolling) {
  if (rolling == m_rolling)
    return;
  m_rolling = rolling;
  emit rollingChanged();
}

void AvatarController::setStatus(const QString &status) {
  if (status == m_status)
    return;
  m_status = status;
  emit statusChanged();
}

void AvatarController::reset() {
  m_progress = {};
  m_avatar = {};
  m_catalog = {};
  m_wornAvatarId = 0;
  m_wornColorId = 0;
  m_wornBackground.clear();
  m_skins.refresh();
  setRolling(false);
  setStatus({});
  emit progressChanged();
  emit avatarChanged();
  emit catalogChanged();
  emit resonanceChanged();
}
