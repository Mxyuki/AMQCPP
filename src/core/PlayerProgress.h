#pragma once

#include <QJsonObject>

// The player's level, experience and currencies, from the login and kept up to date by the server's updates.
struct PlayerProgress {
  int level = 0;
  int xpIntoLevel = 0;
  int xpForLevel = 0;
  int lastGain = 0;
  int tickets = 0;
  int avatarTokens = 0;
  int notes = 0;
  int rhythm = 0;

  static PlayerProgress fromLogin(const QJsonObject &login);

  // Applies an update the server sent; returns false when the command is not one of them.
  bool apply(const QString &command, const QJsonObject &data);

  double xpRatio() const { return xpForLevel > 0 ? double(xpIntoLevel) / xpForLevel : 0.0; }

private:
  void readXp(const QJsonObject &xpInfo);
};
