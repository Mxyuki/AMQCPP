#include "SongPreview.h"

#include <QVideoSink>

SongPreview::SongPreview(QObject *parent) : QObject(parent) {
  m_player.setAudioOutput(&m_audio);
  connect(&m_player, &QMediaPlayer::playbackStateChanged, this, &SongPreview::changed);
  connect(&m_player, &QMediaPlayer::mediaStatusChanged, this, &SongPreview::changed);
  connect(&m_player, &QMediaPlayer::errorOccurred, this, &SongPreview::changed);
  connect(&m_player, &QMediaPlayer::hasVideoChanged, this, &SongPreview::changed);
  connect(&m_player, &QMediaPlayer::sourceChanged, this, &SongPreview::changed);
  connect(&m_player, &QMediaPlayer::durationChanged, this, &SongPreview::changed);
  connect(&m_player, &QMediaPlayer::positionChanged, this, &SongPreview::positionChanged);
}

bool SongPreview::loading() const {
  const QMediaPlayer::MediaStatus status = m_player.mediaStatus();
  return status == QMediaPlayer::LoadingMedia || status == QMediaPlayer::StalledMedia ||
         status == QMediaPlayer::BufferingMedia;
}

void SongPreview::setVolume(qreal volume) {
  if (qFuzzyCompare(m_audio.volume() + 1, static_cast<float>(volume) + 1))
    return;
  m_audio.setVolume(static_cast<float>(volume));
  emit changed();
}

void SongPreview::play(const QUrl &url) {
  if (m_player.source() != url)
    m_player.setSource(url);
  m_player.play();
}

void SongPreview::togglePause() {
  if (playing())
    m_player.pause();
  else if (!m_player.source().isEmpty())
    m_player.play();
}

void SongPreview::seek(qint64 position) {
  m_player.setPosition(position);
}

void SongPreview::stop() {
  m_player.stop();
  m_player.setSource({});
}

void SongPreview::setVideoSink(QVideoSink *sink) {
  m_player.setVideoSink(sink);
}
