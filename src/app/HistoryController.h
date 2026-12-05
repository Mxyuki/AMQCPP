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

  void add(const GameHistory::Game &game);

signals:
  void changed();

private:
  void store() const;

  GameHistory m_history;
};
