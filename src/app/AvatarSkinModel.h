#pragma once

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

#include <QList>
#include <QString>

class AvatarCatalog;

// The skins the avatar page shows: the catalog picked by search, tier and scope.
class AvatarSkinModel : public QAbstractListModel {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(QString search READ search WRITE setSearch NOTIFY filterChanged)
  // A ticket tier, AvatarSkin::NoTier for skins outside the rolls, AnyTier for all.
  Q_PROPERTY(int tier READ tier WRITE setTier NOTIFY filterChanged)
  Q_PROPERTY(Scope scope READ scope WRITE setScope NOTIFY filterChanged)
  Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
  enum class Scope { Owned, Favorites, All, Missing };
  Q_ENUM(Scope)

  static constexpr int AnyTier = -1;

  enum Role {
    AvatarIdRole = Qt::UserRole + 1,
    ColorIdRole,
    TitleRole,
    ColorNameRole,
    TierRole,
    PictureRole,
    BackgroundRole,
    OwnedRole,
    FavoriteRole,
    ActiveRole,
    SizeModifierRole,
  };

  explicit AvatarSkinModel(const AvatarCatalog &catalog, QObject *parent = nullptr);

  int rowCount(const QModelIndex &parent = {}) const override;
  QVariant data(const QModelIndex &index, int role) const override;
  QHash<int, QByteArray> roleNames() const override;

  QString search() const { return m_search; }
  void setSearch(const QString &search);
  int tier() const { return m_tier; }
  void setTier(int tier);
  Scope scope() const { return m_scope; }
  void setScope(Scope scope);

  // The catalog changed: the rows are picked again.
  void refresh();
  // Ownership or favorites changed: the rows keep their place, their marks are redrawn.
  void refreshMarks();

signals:
  void filterChanged();
  void countChanged();

private:
  bool accepts(qsizetype skinIndex) const;

  const AvatarCatalog &m_catalog;
  QList<qsizetype> m_rows;
  QString m_search;
  int m_tier = AnyTier;
  Scope m_scope = Scope::Owned;
};
