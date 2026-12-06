#include "AvatarCatalog.h"

#include <QJsonArray>
#include <QJsonValue>

namespace {

constexpr auto UnlockAvatar = "unlock avatar";
constexpr auto NewFavorite = "new favorite avatar";
constexpr auto RemoveFavorite = "remove favorite avatar";
constexpr auto SetResonanceTarget = "set resonance target";
constexpr auto TicketRollResult = "ticket roll result";
constexpr auto StandardOutfit = "Standard";

bool isOn(const QJsonValue &value) {
  return value.isBool() ? value.toBool() : value.toInt() != 0;
}

AvatarSkin readSkin(int characterId, const QJsonObject &outfit, const QJsonObject &color) {
  AvatarSkin skin;
  skin.characterId = characterId;
  skin.avatarId = outfit.value("avatarId").toInt();
  skin.colorId = color.value("colorId").toInt();
  skin.defaultColorId = outfit.value("defaultColorId").toInt();
  skin.look.avatarName = outfit.value("avatarName").toString();
  skin.look.outfitName = outfit.value("outfitName").toString();
  skin.look.optionName = outfit.value("optionName").toString();
  skin.look.optionActive = true;
  skin.look.colorName = color.value("name").toString();
  skin.look.animated = isOn(color.value("animated"));
  skin.look.stillColorName = color.value("animatedHeadColorName").toString();
  skin.look.sizeModifier = color.value("sizeModifier").toInt();
  // The default color carries the outfit's own tier and price; the other colors their own.
  const QJsonObject &priced = skin.isBaseSkin() ? outfit : color;
  skin.tier = priced.value("tierId").toInt();
  skin.notePrice = skin.isBaseSkin() ? outfit.value("notePrice").toInt() : color.value("price").toInt();
  skin.active = isOn(outfit.value("active")) && isOn(color.value("active"));
  skin.limited = isOn(priced.value("limited"));
  skin.exclusive = isOn(priced.value("exclusive"));
  skin.world = outfit.value("world").toString();
  skin.backgroundFile = color.value("backgroundVert").toString();
  skin.badgeFile = outfit.value("badgeFileName").toString();
  return skin;
}

Avatar readLook(const QJsonObject &description) {
  Avatar look = Avatar::fromJson(description);
  look.optionActive = true;
  return look;
}

}  // namespace

QString AvatarSkin::outfitTitle() const {
  if (look.outfitName == QLatin1String(StandardOutfit))
    return look.avatarName;
  return look.outfitName + ' ' + look.avatarName;
}

bool AvatarSkin::matches(const QString &search) const {
  return look.avatarName.contains(search, Qt::CaseInsensitive)
         || look.outfitName.contains(search, Qt::CaseInsensitive)
         || look.colorName.contains(search, Qt::CaseInsensitive)
         || world.contains(search, Qt::CaseInsensitive);
}

Resonance Resonance::fromJson(const QJsonObject &json) {
  Resonance resonance;
  resonance.avatarId = json.value("avatarId").toInt();
  resonance.colorId = json.value("colorId").toInt();
  for (const QJsonValue &badge : json.value("badges").toArray())
    resonance.badges.append(badge.toString());
  resonance.points = json.value("resonancePoints").toInt();
  resonance.target = json.value("resonanceTarget").toInt();
  return resonance;
}

int Resonance::rollsLeft(bool withToken) const {
  const int perRoll = withToken ? PointsPerTokenRoll : PointsPerRoll;
  return (pointsLeft() + perRoll - 1) / perRoll;
}

RollReward RollReward::fromJson(const QJsonObject &json) {
  static const QHash<QString, Kind> kinds = {{QStringLiteral("avatar"), Kind::Avatar},
                                             {QStringLiteral("color"), Kind::Color},
                                             {QStringLiteral("background"), Kind::Background},
                                             {QStringLiteral("decoration"), Kind::Decoration},
                                             {QStringLiteral("emote"), Kind::Emote}};
  RollReward reward;
  reward.kind = kinds.value(json.value("type").toString(), Kind::Emote);
  reward.tier = json.value("tier").toInt(AvatarSkin::Rare);
  reward.rhythm = json.value("rhythm").toInt();
  const QJsonObject description = json.value("description").toObject();
  switch (reward.kind) {
    case Kind::Avatar:
    case Kind::Color:
      reward.look = readLook(description);
      reward.avatarId = description.value("avatarId").toInt();
      reward.colorId = description.value("colorId").toInt();
      reward.backgroundFile = description.value("backgroundFileName").toString();
      reward.title = reward.kind == Kind::Avatar ? reward.look.outfitName : reward.look.colorName;
      reward.subtitle = reward.look.avatarName;
      break;
    case Kind::Background:
    case Kind::Decoration:
      reward.title = description.value("name").toString();
      reward.pictureFile = description.value("fileName").toString();
      break;
    case Kind::Emote:
      reward.title = description.value("name").toString();
      reward.pictureFile = reward.title;
      break;
  }
  return reward;
}

namespace TicketEconomy {

int levelsToEarn(int level, int ticketsMissing) {
  int levels = 0;
  while (ticketsMissing > 0) {
    ++levels;
    ticketsMissing -= TicketsPerLevel;
    if ((level + levels) % MilestoneLevels == 0)
      ticketsMissing -= MilestoneBonusTickets;
  }
  return levels;
}

}  // namespace TicketEconomy

AvatarCatalog AvatarCatalog::fromLogin(const QJsonObject &login) {
  AvatarCatalog catalog;
  for (const QJsonValue &characterValue : login.value("defaultAvatars").toArray()) {
    const QJsonObject character = characterValue.toObject();
    const int characterId = character.value("characterId").toInt();
    for (const QJsonValue &outfitValue : character.value("avatars").toArray()) {
      const QJsonObject outfit = outfitValue.toObject();
      for (const QJsonValue &color : outfit.value("colors").toArray()) {
        catalog.m_index.insert(key(outfit.value("avatarId").toInt(), color.toObject().value("colorId").toInt()),
                               catalog.m_skins.size());
        catalog.m_skins.append(readSkin(characterId, outfit, color.toObject()));
      }
    }
  }
  const QJsonObject designs = login.value("unlockedDesigns").toObject();
  for (auto outfit = designs.begin(); outfit != designs.end(); ++outfit) {
    const QJsonObject colors = outfit.value().toObject();
    for (auto color = colors.begin(); color != colors.end(); ++color)
      catalog.markOwned(outfit.key().toInt(), color.key().toInt());
  }
  catalog.readFavorites(login.value("favoriteAvatars").toArray());
  catalog.m_resonance = Resonance::fromJson(login.value("resonanceState").toObject());
  for (const QJsonValue &value : login.value("rollTargets").toArray()) {
    const QJsonObject target = value.toObject();
    catalog.m_rollTargets.append(
        {target.value("id").toInt(), target.value("name").toString(), target.value("fileName").toString()});
  }
  return catalog;
}

void AvatarCatalog::readFavorites(const QJsonArray &favorites) {
  for (const QJsonValue &favorite : favorites)
    addFavorite(favorite.toObject());
}

void AvatarCatalog::addFavorite(const QJsonObject &favorite) {
  const QJsonObject avatar = favorite.value("avatar").toObject();
  QJsonObject payload = favorite;
  payload.remove("favoriteId");
  m_favorites.append({favorite.value("favoriteId").toInt(), avatar.value("avatarId").toInt(),
                      avatar.value("colorId").toInt(), payload});
}

bool AvatarCatalog::apply(const QString &command, const QJsonObject &data) {
  if (command == QLatin1String(UnlockAvatar)) {
    if (!isOn(data.value("succ")))
      return true;
    for (const QJsonValue &value : data.value("unlockedAvatars").toArray()) {
      const QJsonObject unlocked = value.toObject();
      markOwned(unlocked.value("avatarId").toInt(), unlocked.value("colorId").toInt());
    }
    return true;
  }
  if (command == QLatin1String(NewFavorite)) {
    addFavorite(data);
    return true;
  }
  if (command == QLatin1String(RemoveFavorite)) {
    const int favoriteId = data.value("favoriteId").toInt();
    m_favorites.removeIf([favoriteId](const AvatarFavorite &favorite) { return favorite.favoriteId == favoriteId; });
    return true;
  }
  if (command == QLatin1String(SetResonanceTarget)) {
    if (isOn(data.value("succ")))
      m_resonance = Resonance::fromJson(data.value("state").toObject());
    return true;
  }
  if (command == QLatin1String(TicketRollResult)) {
    m_resonance = Resonance::fromJson(data.value("resonanceState").toObject());
    return true;
  }
  return false;
}

const AvatarSkin *AvatarCatalog::find(int avatarId, int colorId) const {
  const auto found = m_index.constFind(key(avatarId, colorId));
  return found == m_index.cend() ? nullptr : &m_skins.at(*found);
}

int AvatarCatalog::favoriteId(int avatarId, int colorId) const {
  for (const AvatarFavorite &favorite : m_favorites) {
    if (favorite.avatarId == avatarId && favorite.colorId == colorId)
      return favorite.favoriteId;
  }
  return 0;
}

bool AvatarCatalog::canTarget(const AvatarSkin &skin) const {
  if (skin.tier < AvatarSkin::Epic || owns(skin.avatarId, skin.colorId))
    return false;
  return skin.isBaseSkin() || owns(skin.avatarId, skin.defaultColorId);
}
