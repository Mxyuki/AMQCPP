#include "AvatarSkinModel.h"

#include "AvatarCatalog.h"
#include "CdnImage.h"

namespace {

constexpr int PictureSize = 250;
constexpr int BackgroundSize = 250;

}  // namespace

AvatarSkinModel::AvatarSkinModel(const AvatarCatalog &catalog, QObject *parent)
    : QAbstractListModel(parent), m_catalog(catalog) {}

int AvatarSkinModel::rowCount(const QModelIndex &parent) const {
  return parent.isValid() ? 0 : int(m_rows.size());
}

QVariant AvatarSkinModel::data(const QModelIndex &index, int role) const {
  if (!index.isValid() || index.row() >= m_rows.size())
    return {};
  const AvatarSkin &skin = m_catalog.skins().at(m_rows.at(index.row()));
  switch (role) {
    case AvatarIdRole: return skin.avatarId;
    case ColorIdRole: return skin.colorId;
    case TitleRole: return skin.outfitTitle();
    case ColorNameRole: return skin.look.colorName;
    case TierRole: return skin.tier;
    case PictureRole: return CdnImage::pose(skin.look, CdnImage::Pose::Base, PictureSize);
    case BackgroundRole: return CdnImage::background(skin.backgroundFile, BackgroundSize);
    case OwnedRole: return m_catalog.owns(skin.avatarId, skin.colorId);
    case FavoriteRole: return m_catalog.isFavorite(skin.avatarId, skin.colorId);
    case ActiveRole: return skin.active;
    case SizeModifierRole: return skin.look.sizeModifier;
    default: return {};
  }
}

QHash<int, QByteArray> AvatarSkinModel::roleNames() const {
  return {{AvatarIdRole, "avatarId"},   {ColorIdRole, "colorId"},       {TitleRole, "title"},
          {ColorNameRole, "colorName"}, {TierRole, "tier"},             {PictureRole, "picture"},
          {BackgroundRole, "background"}, {OwnedRole, "owned"},         {FavoriteRole, "favorite"},
          {ActiveRole, "active"},       {SizeModifierRole, "sizeModifier"}};
}

void AvatarSkinModel::setSearch(const QString &search) {
  const QString trimmed = search.trimmed();
  if (trimmed == m_search)
    return;
  m_search = trimmed;
  emit filterChanged();
  refresh();
}

void AvatarSkinModel::setTier(int tier) {
  if (tier == m_tier)
    return;
  m_tier = tier;
  emit filterChanged();
  refresh();
}

void AvatarSkinModel::setScope(Scope scope) {
  if (scope == m_scope)
    return;
  m_scope = scope;
  emit filterChanged();
  refresh();
}

bool AvatarSkinModel::accepts(qsizetype skinIndex) const {
  const AvatarSkin &skin = m_catalog.skins().at(skinIndex);
  if (m_tier != AnyTier && skin.tier != m_tier)
    return false;
  const bool owned = m_catalog.owns(skin.avatarId, skin.colorId);
  switch (m_scope) {
    case Scope::Owned:
      if (!owned)
        return false;
      break;
    case Scope::Favorites:
      if (!m_catalog.isFavorite(skin.avatarId, skin.colorId))
        return false;
      break;
    case Scope::Missing:
      if (owned)
        return false;
      break;
    case Scope::All: break;
  }
  return m_search.isEmpty() || skin.matches(m_search);
}

void AvatarSkinModel::refresh() {
  QList<qsizetype> rows;
  for (qsizetype index = 0; index < m_catalog.skins().size(); ++index) {
    if (accepts(index))
      rows.append(index);
  }
  beginResetModel();
  m_rows = std::move(rows);
  endResetModel();
  emit countChanged();
}

void AvatarSkinModel::refreshMarks() {
  if (m_scope == Scope::All) {
    if (!m_rows.isEmpty())
      emit dataChanged(index(0), index(int(m_rows.size()) - 1), {OwnedRole, FavoriteRole});
    return;
  }
  refresh();
}
