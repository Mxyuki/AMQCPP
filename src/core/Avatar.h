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

  static Avatar fromJson(const QJsonObject &json);
  static QUrl badgeUrl(const QString &fileName);

  bool isValid() const { return !avatarName.isEmpty(); }
  QUrl headUrl() const;
};
