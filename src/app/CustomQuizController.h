#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QSortFilterProxyModel>
#include <QVariantMap>

#include "CustomQuizListModel.h"

class AmqSession;

// The custom quiz browser: one category at a time (official, public, favorites, the player's own, their friends'),
// narrowed by a search. The public list is too big for the socket, so AMQ serves it over HTTP.
class CustomQuizController : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(QString category READ category NOTIFY categoryChanged)
  Q_PROPERTY(QSortFilterProxyModel *quizzes READ quizzes CONSTANT)
  Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
  Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
  Q_PROPERTY(QString error READ error NOTIFY errorChanged)

public:
  explicit CustomQuizController(AmqSession *session, QObject *parent = nullptr);

  QString category() const { return m_category; }
  QSortFilterProxyModel *quizzes() { return &m_filter; }
  QString searchText() const { return m_searchText; }
  void setSearchText(const QString &text);
  bool loading() const { return m_loading; }
  QString error() const { return m_error; }

  // category: official, public, favorites, mine or friends.
  Q_INVOKABLE void load(const QString &category);
  Q_INVOKABLE QVariantMap quiz(int quizId) const;

  void handleCommand(const QString &name, const QJsonValue &data);
  void reset();

signals:
  void commandRequested(const QString &type, const QString &command, const QJsonObject &data);
  void categoryChanged();
  void searchTextChanged();
  void loadingChanged();
  void errorChanged();

private:
  void show(const QJsonArray &quizzes, bool byLikes);
  void fetchPublicList(int loadId, const QString &listId);
  void setLoading(bool loading);
  void setError(const QString &error);

  AmqSession *m_session;
  CustomQuizListModel m_model;
  QSortFilterProxyModel m_filter;
  QString m_category;
  QString m_searchText;
  QString m_error;
  QString m_publicListId;
  QJsonArray m_publicList;
  int m_loadId = 0;
  bool m_loading = false;
};
