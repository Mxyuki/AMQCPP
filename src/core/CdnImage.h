#pragma once

#include <QString>
#include <QUrl>

struct Avatar;

// Where AMQ's image server keeps its pictures (mirrors cdnFormater.js).
namespace CdnImage {

enum class Pose { Base = 1, Thinking, Waiting, Wrong, Right, Confused };

QUrl badge(const QString &fileName, int size = 100);
QUrl emote(const QString &name, int size = 100);
QUrl medal(const QString &name, int size = 100);
QUrl ticket(int tier, int size = 50);
QUrl currency(const QString &name, int size = 30);
QUrl background(const QString &fileName, int size = 400);
QUrl decoration(const QString &fileName, int size = 350);
QUrl gameCategory(const QString &name);
QUrl noteIcon();
QUrl head(const Avatar &avatar, int size = 150);
QUrl pose(const Avatar &avatar, Pose pose, int size = 500);
QUrl storeIcon(const QString &avatarName, const QString &outfitName);
QUrl animatedSkeleton(const QString &avatarName, const QString &outfitName, bool large);
QUrl animatedAtlas(const QString &avatarName, const QString &outfitName, bool large);

}  // namespace CdnImage
