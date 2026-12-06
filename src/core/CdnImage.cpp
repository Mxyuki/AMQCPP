#include "CdnImage.h"

#include <QStringList>

#include "Avatar.h"

namespace {

constexpr auto CdnRoot = "https://animemusicquiz.com/cdn/v1";
// The note icon is not on the image server: the site serves it with its own pages.
constexpr auto NoteIconUrl = "https://animemusicquiz.com/img/ui/currency/Icon_Normal.svg";
constexpr auto AnimatedFolder = "Animated";
constexpr auto InactiveOptionPrefix = "No ";
constexpr auto WebpSuffix = ".webp";
constexpr auto SvgSuffix = ".svg";
constexpr int GameCategorySize = 250;
constexpr int StoreIconSize = 150;

QUrl buildUrl(const QStringList &segments) {
  QByteArray path = CdnRoot;
  for (const QString &segment : segments)
    path += '/' + QUrl::toPercentEncoding(segment);
  return QUrl::fromEncoded(path);
}

QString sizeFolder(int size) {
  return QStringLiteral("%1px").arg(size);
}

QString webp(const QString &name) {
  return name + QLatin1String(WebpSuffix);
}

QString optionFolder(const Avatar &avatar) {
  return avatar.optionActive ? avatar.optionName : QLatin1String(InactiveOptionPrefix) + avatar.optionName;
}

QString poseFile(CdnImage::Pose pose) {
  switch (pose) {
    case CdnImage::Pose::Thinking: return webp(QStringLiteral("Thinking"));
    case CdnImage::Pose::Waiting: return webp(QStringLiteral("Waiting"));
    case CdnImage::Pose::Wrong: return webp(QStringLiteral("Wrong"));
    case CdnImage::Pose::Right: return webp(QStringLiteral("Right"));
    case CdnImage::Pose::Confused: return webp(QStringLiteral("Confused"));
    case CdnImage::Pose::Base: break;
  }
  return webp(QStringLiteral("Basic"));
}

// Store icons write the outfit in lower case with dashes: "Cat Cafe" becomes "cat-cafe".
QString storeIconName(const QString &avatarName, const QString &outfitName) {
  QString name = avatarName + '_' + outfitName.toLower().replace(' ', '_');
  return name.replace(' ', '-');
}

QUrl animatedFile(const QString &avatarName, const QString &outfitName, bool large, const QString &file) {
  return buildUrl({QStringLiteral("avatars"), avatarName, outfitName, QString::fromLatin1(AnimatedFolder),
                   large ? QStringLiteral("Large2") : QStringLiteral("Small2"), file});
}

}  // namespace

namespace CdnImage {

QUrl badge(const QString &fileName, int size) {
  return buildUrl({QStringLiteral("badges"), sizeFolder(size), fileName});
}

QUrl emote(const QString &name, int size) {
  return buildUrl({QStringLiteral("emotes"), sizeFolder(size), webp(name)});
}

QUrl medal(const QString &name, int size) {
  return buildUrl({QStringLiteral("ui"), QStringLiteral("custom-quiz"), QStringLiteral("medals"), sizeFolder(size),
                   webp(name)});
}

QUrl ticket(int tier, int size) {
  return currency(QStringLiteral("ticket%1").arg(tier), size);
}

QUrl currency(const QString &name, int size) {
  return buildUrl({QStringLiteral("ui"), QStringLiteral("currency"), sizeFolder(size), webp(name)});
}

QUrl background(const QString &fileName, int size) {
  if (fileName.endsWith(QLatin1String(SvgSuffix)))
    return buildUrl({QStringLiteral("backgrounds"), QStringLiteral("svg"), fileName});
  return buildUrl({QStringLiteral("backgrounds"), sizeFolder(size), fileName});
}

QUrl decoration(const QString &fileName, int size) {
  return buildUrl({QStringLiteral("ui"), QStringLiteral("decorations"), sizeFolder(size), fileName});
}

QUrl gameCategory(const QString &name) {
  return buildUrl({QStringLiteral("ui"), QStringLiteral("game-categories"), sizeFolder(GameCategorySize),
                   webp(name)});
}

QUrl noteIcon() {
  return QUrl(QString::fromLatin1(NoteIconUrl));
}

QUrl head(const Avatar &avatar, int size) {
  return buildUrl({QStringLiteral("avatars"), avatar.avatarName, avatar.outfitName, optionFolder(avatar),
                   avatar.pictureColor(), sizeFolder(size), webp(QStringLiteral("Head"))});
}

QUrl pose(const Avatar &avatar, Pose pose, int size) {
  return buildUrl({QStringLiteral("avatars"), avatar.avatarName, avatar.outfitName, optionFolder(avatar),
                   avatar.pictureColor(), sizeFolder(size), poseFile(pose)});
}

QUrl storeIcon(const QString &avatarName, const QString &outfitName) {
  return buildUrl({QStringLiteral("store-categories"), sizeFolder(StoreIconSize),
                   webp(storeIconName(avatarName, outfitName))});
}

QUrl animatedSkeleton(const QString &avatarName, const QString &outfitName, bool large) {
  return animatedFile(avatarName, outfitName, large, QStringLiteral("Base.json"));
}

QUrl animatedAtlas(const QString &avatarName, const QString &outfitName, bool large) {
  return animatedFile(avatarName, outfitName, large, QStringLiteral("Base.atlas"));
}

}  // namespace CdnImage
