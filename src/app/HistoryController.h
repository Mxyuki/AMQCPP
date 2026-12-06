#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

#include <QVariantList>

#include "GameHistory.h"

// The history page: the last games played on this device, kept in a file.
class HistoryController : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(QVariantList games READ games NOTIFY changed)

public:
  explicit HistoryController(QObject *parent = nullptr);

  QVariantList games() const;

  Q_INVOKABLE void clear();
  // One game (by its place in the list) or, with -1, every game, as JSON to share.
  Q_INVOKABLE QString exportText(int index) const;

  void add(const GameHistory::Game &game);
  QList<SongInfo> songsOf(int gameIndex) const;

signals:
  void changed();

private:
  void store() const;

  GameHistory m_history;
};
