#pragma once

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

#include <QList>

#include "Lobby.h"
#include "TeamPalette.h"

// The players, or the spectators, of the current room, with their team and its color.
class ParticipantModel : public QAbstractListModel {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")

public:
  enum Role { NameRole = Qt::UserRole + 1, LevelRole, ReadyRole, HostRole, SelfRole, AvatarUrlRole, TeamRole, TeamColorRole };

  using QAbstractListModel::QAbstractListModel;

  int rowCount(const QModelIndex &parent = {}) const override;
  QVariant data(const QModelIndex &index, int role) const override;
  QHash<int, QByteArray> roleNames() const override;

  void setParticipants(const QList<Lobby::Participant> &people, const QString &hostName, const QString &selfName,
                       const TeamPalette &palette);

private:
  QList<Lobby::Participant> m_people;
  QString m_hostName;
  QString m_selfName;
  TeamPalette m_palette;
};
