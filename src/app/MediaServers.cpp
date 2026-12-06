#include "MediaServers.h"

#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRandomGenerator>
#include <QUrl>

#include <algorithm>
#include <iterator>

#include "AppSettings.h"

namespace {

constexpr auto ServerKey = "playback/server";
// AMQ's own connection test downloads this video from each server.
constexpr auto TestVideo = "92ntpw.webm";
constexpr int TestTimeoutMs = 20000;
constexpr int CacheBusterRange = 100000;
constexpr int Untested = 0;
constexpr int Failed = -1;

struct Server {
  const char *name;
  const char *url;
};

constexpr Server Servers[] = {{"eudist", "https://eudist.animemusicquiz.com/"},
                              {"naedist", "https://naedist.animemusicquiz.com/"},
                              {"nawdist", "https://nawdist.animemusicquiz.com/"}};
constexpr int ServerCount = static_cast<int>(std::size(Servers));

int savedServer() {
  const int index = appSettings()->value(QString::fromLatin1(ServerKey), 0).toInt();
  return index >= 0 && index < ServerCount ? index : 0;
}

}  // namespace

MediaServers::MediaServers(QObject *parent) : QObject(parent), m_timings(ServerCount, Untested) {}

QStringList MediaServers::endpoints() {
  const int chosen = savedServer();
  QStringList list{QString::fromLatin1(Servers[chosen].url)};
  for (int index = 0; index < ServerCount; ++index) {
    if (index != chosen)
      list.append(QString::fromLatin1(Servers[index].url));
  }
  return list;
}

int MediaServers::current() const {
  return savedServer();
}

void MediaServers::setCurrent(int index) {
  if (index < 0 || index >= ServerCount)
    return;
  const bool changed = index != current();
  appSettings()->setValue(QString::fromLatin1(ServerKey), index);
  if (changed)
    emit currentChanged();
}

QStringList MediaServers::names() const {
  QStringList list;
  for (const Server &server : Servers)
    list.append(QString::fromLatin1(server.name));
  return list;
}

void MediaServers::test() {
  if (testing())
    return;
  m_timings = QVariantList(ServerCount, Untested);
  m_testing = 0;
  emit testChanged();
  testNext();
}

void MediaServers::testOnce() {
  if (!appSettings()->contains(QString::fromLatin1(ServerKey)))
    test();
}

// One server at a time: downloads running side by side would share the bandwidth and blur the comparison.
void MediaServers::testNext() {
  if (m_testing >= ServerCount) {
    pickFastest();
    return;
  }
  const int cacheBuster = QRandomGenerator::global()->bounded(CacheBusterRange);
  QNetworkRequest request(QUrl(QString::fromLatin1(Servers[m_testing].url) + QString::fromLatin1(TestVideo) +
                               QStringLiteral("?t=%1").arg(cacheBuster)));
  request.setTransferTimeout(TestTimeoutMs);
  m_clock.start();
  m_reply = m_network.get(request);
  connect(m_reply, &QNetworkReply::finished, this, [this, reply = m_reply.data()] { finishTest(reply); });
}

void MediaServers::finishTest(QNetworkReply *reply) {
  reply->deleteLater();
  const bool downloaded = reply->error() == QNetworkReply::NoError && !reply->readAll().isEmpty();
  m_timings[m_testing] = downloaded ? std::max<qint64>(1, m_clock.elapsed()) : Failed;
  ++m_testing;
  emit testChanged();
  testNext();
}

void MediaServers::pickFastest() {
  int fastest = -1;
  for (int index = 0; index < ServerCount; ++index) {
    const int time = m_timings.at(index).toInt();
    if (time > 0 && (fastest < 0 || time < m_timings.at(fastest).toInt()))
      fastest = index;
  }
  m_testing = -1;
  // When no server answered, nothing is saved, so the next run tries again.
  if (fastest >= 0)
    setCurrent(fastest);
  emit testChanged();
}
