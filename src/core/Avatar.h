#pragma once

#include <QJsonObject>
#include <QString>
#include <QUrl>

// What an avatar looks like, and where the AMQ image server keeps its pictures.
struct Avatar {
  QString avatarName;
  QString outfitName;
  QString optionName;
  QString colorName;
  bool optionActive = false;
  // Animated avatars are Spine animations; their heads and stills use this color instead.
  bool animated = false;
  QString stillColorName;
  // How much wider than its box AMQ draws the picture, in percent: pictures with more room around the character
  // are drawn bigger, so every character comes out the same size.
  int sizeModifier = 0;

  static Avatar fromJson(const QJsonObject &json);
  static QUrl badgeUrl(const QString &fileName);

  bool isValid() const { return !avatarName.isEmpty(); }
  bool isAnimated() const;
  // The color of the still pictures: an animated avatar's own color has none on the server.
  QString pictureColor() const { return isAnimated() ? stillColorName : colorName; }
  QUrl headUrl() const;
};
