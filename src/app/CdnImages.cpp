#include "CdnImages.h"

#include "CdnImage.h"

QUrl CdnImages::badge(const QString &fileName, int size) const {
  return CdnImage::badge(fileName, size);
}

QUrl CdnImages::emote(const QString &name, int size) const {
  return CdnImage::emote(name, size);
}

QUrl CdnImages::medal(const QString &name, int size) const {
  return CdnImage::medal(name, size);
}

QUrl CdnImages::ticket(int tier, int size) const {
  return CdnImage::ticket(tier, size);
}

QUrl CdnImages::currency(const QString &name, int size) const {
  return CdnImage::currency(name, size);
}

QUrl CdnImages::background(const QString &fileName, int size) const {
  return CdnImage::background(fileName, size);
}

QUrl CdnImages::gameCategory(const QString &name) const {
  return CdnImage::gameCategory(name);
}

QUrl CdnImages::noteIcon() const {
  return CdnImage::noteIcon();
}

QUrl CdnImages::storeIcon(const QString &avatarName, const QString &outfitName) const {
  return CdnImage::storeIcon(avatarName, outfitName);
}
