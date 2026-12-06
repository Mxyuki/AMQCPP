#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

#include <QAudioOutput>
#include <QMediaPlayer>
#include <QUrl>

class QVideoSink;

// Plays one song of the library from its link: the mp3, or a video shown in the sink of the window that is open.
class SongPreview : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(QUrl source READ source NOTIFY changed)
  Q_PROPERTY(bool playing READ playing NOTIFY changed)
  Q_PROPERTY(bool loading READ loading NOTIFY changed)
  Q_PROPERTY(bool failed READ failed NOTIFY changed)
  Q_PROPERTY(bool hasVideo READ hasVideo NOTIFY changed)
  Q_PROPERTY(qreal volume READ volume WRITE setVolume NOTIFY changed)
  Q_PROPERTY(qint64 position READ position NOTIFY positionChanged)
  Q_PROPERTY(qint64 duration READ duration NOTIFY changed)
  Q_PROPERTY(bool paused READ paused NOTIFY changed)

public:
  explicit SongPreview(QObject *parent = nullptr);

  QUrl source() const { return m_player.source(); }
  bool playing() const { return m_player.playbackState() == QMediaPlayer::PlayingState; }
  bool loading() const;
  bool failed() const { return m_player.error() != QMediaPlayer::NoError; }
  bool hasVideo() const { return m_player.hasVideo(); }
  qreal volume() const { return m_audio.volume(); }
  void setVolume(qreal volume);
  qint64 position() const { return m_player.position(); }
  qint64 duration() const { return m_player.duration(); }
  bool paused() const { return m_player.playbackState() == QMediaPlayer::PausedState; }

  Q_INVOKABLE void play(const QUrl &url);
  Q_INVOKABLE void togglePause();
  Q_INVOKABLE void seek(qint64 position);
  Q_INVOKABLE void stop();
  Q_INVOKABLE void setVideoSink(QVideoSink *sink);

signals:
  void changed();
  void positionChanged();

private:
  QMediaPlayer m_player;
  QAudioOutput m_audio;
};
