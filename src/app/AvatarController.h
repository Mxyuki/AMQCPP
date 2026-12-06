#pragma once

#include <QJsonObject>
#include <QJsonValue>
#include <QObject>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include "Avatar.h"
#include "AvatarCatalog.h"
#include "AvatarSkinModel.h"
#include "PlayerProgress.h"

// The player's own progress and avatar space: level and experience, the currencies, the skins owned and the shop,
// favorites, ticket rolls and the resonance target.
class AvatarController : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(int level READ level NOTIFY progressChanged)
  Q_PROPERTY(int xpIntoLevel READ xpIntoLevel NOTIFY progressChanged)
  Q_PROPERTY(int xpForLevel READ xpForLevel NOTIFY progressChanged)
  Q_PROPERTY(double xpRatio READ xpRatio NOTIFY progressChanged)
  Q_PROPERTY(int tickets READ tickets NOTIFY progressChanged)
  Q_PROPERTY(int avatarTokens READ avatarTokens NOTIFY progressChanged)
  Q_PROPERTY(int notes READ notes NOTIFY progressChanged)
  Q_PROPERTY(int rhythm READ rhythm NOTIFY progressChanged)
  Q_PROPERTY(QUrl portrait READ portrait NOTIFY avatarChanged)
  Q_PROPERTY(QUrl portraitBackground READ portraitBackground NOTIFY avatarChanged)
  Q_PROPERTY(QString wornTitle READ wornTitle NOTIFY avatarChanged)
  Q_PROPERTY(AvatarSkinModel *skins READ skins CONSTANT)
  Q_PROPERTY(int ownedCount READ ownedCount NOTIFY catalogChanged)
  Q_PROPERTY(int skinCount READ skinCount NOTIFY catalogChanged)
  Q_PROPERTY(QVariantMap resonance READ resonance NOTIFY resonanceChanged)
  Q_PROPERTY(QVariantList rollTargets READ rollTargets NOTIFY catalogChanged)
  Q_PROPERTY(bool rolling READ rolling NOTIFY rollingChanged)
  Q_PROPERTY(QString status READ status NOTIFY statusChanged)
  Q_PROPERTY(int rollPrice READ rollPrice CONSTANT)
  Q_PROPERTY(int tokensPerRoll READ tokensPerRoll CONSTANT)

public:
  static constexpr int SingleRoll = 1;
  static constexpr int TenRoll = 10;

  explicit AvatarController(QObject *parent = nullptr);

  int level() const { return m_progress.level; }
  int xpIntoLevel() const { return m_progress.xpIntoLevel; }
  int xpForLevel() const { return m_progress.xpForLevel; }
  double xpRatio() const { return m_progress.xpRatio(); }
  int tickets() const { return m_progress.tickets; }
  int avatarTokens() const { return m_progress.avatarTokens; }
  int notes() const { return m_progress.notes; }
  int rhythm() const { return m_progress.rhythm; }
  // The player's avatar standing, as in a game; empty when it has no still picture.
  QUrl portrait() const;
  QUrl portraitBackground() const;
  QString wornTitle() const;
  AvatarSkinModel *skins() { return &m_skins; }
  int ownedCount() const { return m_catalog.ownedCount(); }
  int skinCount() const { return int(m_catalog.skins().size()); }
  QVariantMap resonance() const;
  QVariantList rollTargets() const;
  bool rolling() const { return m_rolling; }
  QString status() const { return m_status; }
  static int rollPrice() { return TicketEconomy::RollPrice; }
  static int tokensPerRoll() { return TicketEconomy::TokensPerRoll; }

  // Everything the skin dialog shows about one skin.
  Q_INVOKABLE QVariantMap skin(int avatarId, int colorId) const;
  Q_INVOKABLE void wear(int avatarId, int colorId);
  Q_INVOKABLE void toggleFavorite(int avatarId, int colorId);
  Q_INVOKABLE void setResonanceTarget(int avatarId, int colorId);
  // Rolls 1 or 10 tickets; a target id above 0 spends tokens to aim at it.
  Q_INVOKABLE bool canRoll(int amount, int targetId) const;
  Q_INVOKABLE void roll(int amount, int targetId);

  // The quiz reward also arrives for other players' seats: selfReward says whether this one is the player's.
  void handleCommand(const QString &name, const QJsonValue &data, bool selfReward);
  void reset();

signals:
  void commandRequested(const QString &type, const QString &command, const QJsonObject &data);
  void progressChanged();
  void avatarChanged();
  void catalogChanged();
  void resonanceChanged();
  void rollingChanged();
  void statusChanged();
  // The prizes of the roll just made, in the order the server drew them.
  void rolled(const QVariantList &rewards);

private:
  void readLogin(const QJsonObject &login);
  void readWorn(const QJsonObject &current);
  void receiveRoll(const QJsonObject &result);
  void receiveWear(const QJsonObject &reply);
  void setRolling(bool rolling);
  void setStatus(const QString &status);
  QVariantMap rewardMap(const RollReward &reward) const;

  PlayerProgress m_progress;
  Avatar m_avatar;
  AvatarCatalog m_catalog;
  AvatarSkinModel m_skins;
  int m_wornAvatarId = 0;
  int m_wornColorId = 0;
  QString m_wornBackground;
  QJsonValue m_frontDecorationId;
  QJsonValue m_backDecorationId;
  bool m_rolling = false;
  QString m_status;
};
