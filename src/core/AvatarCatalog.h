#pragma once

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>

#include "Avatar.h"

// One skin of the avatar shop: an outfit in one color. An outfit's default color is the outfit itself.
struct AvatarSkin {
  // AMQ's ticket tiers; skins outside the ticket rolls have none.
  enum Tier { NoTier = 0, Common = 1, Rare = 2, Epic = 3, Legendary = 4 };

  int characterId = 0;
  int avatarId = 0;
  int colorId = 0;
  int defaultColorId = 0;
  Avatar look;
  int tier = NoTier;
  int notePrice = 0;
  bool active = false;
  bool limited = false;
  bool exclusive = false;
  QString world;
  QString backgroundFile;
  QString badgeFile;

  bool isBaseSkin() const { return colorId == defaultColorId; }
  // "Spring Honoka" for an outfit, the plain name for the standard one.
  QString outfitTitle() const;
  bool matches(const QString &search) const;
};

struct AvatarFavorite {
  int favoriteId = 0;
  int avatarId = 0;
  int colorId = 0;
  QJsonObject payload;
};

// The resonance system: every roll earns a point toward the target skin, two with a token aimed at it.
struct Resonance {
  static constexpr int PointsPerRoll = 1;
  static constexpr int PointsPerTokenRoll = 2;
  // Points beyond this are lost while no target is set.
  static constexpr int MaxPointsWithoutTarget = 50;

  int avatarId = 0;
  int colorId = 0;
  QStringList badges;
  int points = 0;
  int target = 0;

  static Resonance fromJson(const QJsonObject &json);

  bool hasTarget() const { return avatarId > 0; }
  int pointsLeft() const { return hasTarget() ? qMax(0, target - points) : 0; }
  int rollsLeft(bool withToken) const;
};

// A roll focus: a character or a season, each roll then has even odds of landing on it.
struct RollTarget {
  int id = 0;
  QString name;
  QString badgeFile;
};

// One prize of a ticket roll, ready to show.
struct RollReward {
  enum class Kind { Avatar, Color, Background, Decoration, Emote };

  Kind kind = Kind::Avatar;
  int tier = AvatarSkin::Common;
  int rhythm = 0;
  int avatarId = 0;
  int colorId = 0;
  Avatar look;
  QString title;
  QString subtitle;
  QString pictureFile;
  QString backgroundFile;

  static RollReward fromJson(const QJsonObject &json);
};

namespace TicketEconomy {

constexpr int RollPrice = 2;
constexpr int TokensPerRoll = 1;
constexpr int TicketsPerLevel = 1;
constexpr int MilestoneLevels = 10;
constexpr int MilestoneBonusTickets = 5;

// Levels to gain, from the given one, before the tickets earned on the way cover the shortfall.
int levelsToEarn(int level, int ticketsMissing);

}  // namespace TicketEconomy

// The avatar shop as the login describes it: every skin, those the player owns, favorites and roll targets.
class AvatarCatalog {
public:
  static AvatarCatalog fromLogin(const QJsonObject &login);

  // Applies a store reply; returns false when the command is not one of them.
  bool apply(const QString &command, const QJsonObject &data);

  const QList<AvatarSkin> &skins() const { return m_skins; }
  const AvatarSkin *find(int avatarId, int colorId) const;
  bool owns(int avatarId, int colorId) const { return m_owned.contains(key(avatarId, colorId)); }
  int ownedCount() const { return int(m_owned.size()); }
  // The favorite showing this skin on its own background, 0 when there is none.
  int favoriteId(int avatarId, int colorId) const;
  bool isFavorite(int avatarId, int colorId) const { return favoriteId(avatarId, colorId) != 0; }
  const QList<AvatarFavorite> &favorites() const { return m_favorites; }
  const Resonance &resonance() const { return m_resonance; }
  const QList<RollTarget> &rollTargets() const { return m_rollTargets; }
  // Epic and legendary skins can be targeted; a color only once its outfit is owned.
  bool canTarget(const AvatarSkin &skin) const;

  void markOwned(int avatarId, int colorId) { m_owned.insert(key(avatarId, colorId)); }

private:
  static quint64 key(int avatarId, int colorId) { return (quint64(quint32(avatarId)) << 32) | quint32(colorId); }
  void readFavorites(const QJsonArray &favorites);
  void addFavorite(const QJsonObject &favorite);

  QList<AvatarSkin> m_skins;
  QHash<quint64, qsizetype> m_index;
  QSet<quint64> m_owned;
  QList<AvatarFavorite> m_favorites;
  Resonance m_resonance;
  QList<RollTarget> m_rollTargets;
};
