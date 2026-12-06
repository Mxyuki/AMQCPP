#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

#include <QElapsedTimer>
#include <QNetworkAccessManager>
#include <QPointer>
#include <QStringList>
#include <QVariantList>

class QNetworkReply;

// The servers AMQ streams songs from (eudist, naedist, nawdist). The player picks one, or the app downloads AMQ's
// own test video from each, one after the other, and keeps the fastest; it does so by itself once, on the first run.
// The quiz tries the chosen server first and the others after it.
class MediaServers : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(int current READ current WRITE setCurrent NOTIFY currentChanged)
  Q_PROPERTY(QStringList names READ names CONSTANT)
  Q_PROPERTY(bool testing READ testing NOTIFY testChanged)
  // Download time of the test video per server in milliseconds: 0 untested, -1 failed.
  Q_PROPERTY(QVariantList timings READ timings NOTIFY testChanged)

public:
  explicit MediaServers(QObject *parent = nullptr);

  // Every server's address, the chosen one first.
  static QStringList endpoints();

  int current() const;
  void setCurrent(int index);
  QStringList names() const;
  bool testing() const { return m_testing >= 0; }
  QVariantList timings() const { return m_timings; }

  Q_INVOKABLE void test();
  // Tests only when no server was ever chosen or measured.
  void testOnce();

signals:
  void currentChanged();
  void testChanged();

private:
  void testNext();
  void finishTest(QNetworkReply *reply);
  void pickFastest();

  QNetworkAccessManager m_network;
  QPointer<QNetworkReply> m_reply;
  QElapsedTimer m_clock;
  QVariantList m_timings;
  int m_testing = -1;
};
