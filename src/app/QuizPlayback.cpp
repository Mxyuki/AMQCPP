#include "QuizPlayback.h"


#include <algorithm>
#include <cmath>

#include "AppSettings.h"

namespace {

constexpr int DefaultQuality = 720;
constexpr qreal DefaultVolume = 0.5;
constexpr auto QualityKey = "playback/quality";
constexpr auto VolumeKey = "playback/volume";
constexpr auto SecureScheme = "https://";
constexpr auto EncryptedPath = "internals/dist.php?enc=";
constexpr double ReplayAndBufferSeconds = 10;
constexpr qint64 MillisecondsPerSecond = 1000;

const QStringList &endpoints() {
  static const QStringList list{QStringLiteral("https://eudist.animemusicquiz.com/"),
                                QStringLiteral("https://nawdist.animemusicquiz.com/"),
                                QStringLiteral("https://naedist.animemusicquiz.com/")};
  return list;
}

// The wanted resolution first, then the lower ones, then the higher ones.
QList<int> resolutionOrder(int wanted) {
  QList<int> order{wanted};
  for (int resolution : {720, 480, 0}) {
    if (resolution < wanted)
      order.append(resolution);
  }
  for (int resolution : {0, 480, 720}) {
    if (resolution > wanted)
      order.append(resolution);
  }
  return order;
}

}  // namespace

QuizPlayback::Slot::Slot(QuizPlayback *owner) {
  player.setAudioOutput(&audio);
  connect(&player, &QMediaPlayer::mediaStatusChanged, owner,
          [owner, this](QMediaPlayer::MediaStatus status) { owner->handleStatus(*this, status); });
  connect(&player, &QMediaPlayer::errorOccurred, owner, [owner, this] { owner->tryNextCandidate(*this); });
}

QuizPlayback::QuizPlayback(QObject *parent) : QObject(parent) {
  const auto settings = appSettings();
  m_quality = settings->value(QString::fromLatin1(QualityKey), DefaultQuality).toInt();
  m_volume = settings->value(QString::fromLatin1(VolumeKey), DefaultVolume).toReal();
  for (auto &slot : m_slots) {
    slot = std::make_unique<Slot>(this);
    slot->audio.setVolume(static_cast<float>(m_volume));
    connect(&slot->player, &QMediaPlayer::hasVideoChanged, this, &QuizPlayback::hasVideoChanged);
  }
}

QuizPlayback::~QuizPlayback() = default;

bool QuizPlayback::hasVideo() const {
  return current().player.hasVideo();
}

void QuizPlayback::setQuality(int quality) {
  if (m_quality == quality)
    return;
  m_quality = quality;
  appSettings()->setValue(QString::fromLatin1(QualityKey), quality);
  emit qualityChanged();
}

void QuizPlayback::setVolume(qreal volume) {
  const qreal clamped = std::clamp(volume, 0.0, 1.0);
  if (qFuzzyCompare(m_volume + 1, clamped + 1))
    return;
  m_volume = clamped;
  for (auto &slot : m_slots)
    slot->audio.setVolume(static_cast<float>(clamped));
  appSettings()->setValue(QString::fromLatin1(VolumeKey), clamped);
  emit volumeChanged();
}

void QuizPlayback::setVideoSink(QVideoSink *sink) {
  m_sink = sink;
  current().player.setVideoSink(sink);
}

void QuizPlayback::load(const Quiz::Media &media) {
  Slot &slot = idle();
  slot.player.stop();
  slot.media = media;
  slot.started = false;
  slot.ready = false;
  slot.startMs = 0;
  buildCandidates(slot);
  tryNextCandidate(slot);
}

void QuizPlayback::playLoaded() {
  current().player.stop();
  current().player.setVideoSink(nullptr);
  m_currentIndex = 1 - m_currentIndex;
  current().player.setVideoSink(m_sink);
  current().player.play();
  emit hasVideoChanged();
}

void QuizPlayback::replay() {
  current().player.setPosition(current().startMs);
  current().player.play();
}

void QuizPlayback::stop() {
  for (auto &slot : m_slots)
    slot->player.stop();
}

void QuizPlayback::buildCandidates(Slot &slot) const {
  slot.candidates.clear();
  for (int resolution : resolutionOrder(m_quality)) {
    const QString file = slot.media.files.value(resolution);
    if (file.isEmpty())
      continue;
    if (file.startsWith(QLatin1String(SecureScheme))) {
      slot.candidates.append({resolution, QUrl(file)});
      continue;
    }
    const QString path = slot.media.encrypted ? QString::fromLatin1(EncryptedPath) + file : file;
    for (const QString &endpoint : endpoints())
      slot.candidates.append({resolution, QUrl(endpoint + path)});
  }
}

void QuizPlayback::tryNextCandidate(Slot &slot) {
  if (slot.candidates.isEmpty()) {
    markReady(slot);
    return;
  }
  const Candidate next = slot.candidates.takeFirst();
  slot.started = false;
  slot.player.setSource(next.url);
}

void QuizPlayback::handleStatus(Slot &slot, QMediaPlayer::MediaStatus status) {
  const bool loaded = status == QMediaPlayer::LoadedMedia || status == QMediaPlayer::BufferedMedia;
  if (!loaded || slot.started)
    return;
  slot.started = true;

  const Quiz::Media &media = slot.media;
  const double bufferSeconds = (media.playLength + ReplayAndBufferSeconds) * media.playbackSpeed;
  const double durationSeconds = static_cast<double>(slot.player.duration()) / MillisecondsPerSecond;
  const double room = std::max(0.0, durationSeconds - bufferSeconds);
  const double startSeconds = std::floor(room * media.startPercent) + media.startSeconds * media.playbackSpeed;
  slot.startMs = static_cast<qint64>(startSeconds) * MillisecondsPerSecond;
  slot.player.setPlaybackRate(media.playbackSpeed);
  slot.player.setPosition(slot.startMs);
  markReady(slot);
}

void QuizPlayback::markReady(Slot &slot) {
  if (slot.ready)
    return;
  slot.ready = true;
  emit ready(slot.media.songId);
}
