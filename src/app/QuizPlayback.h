#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

#include <QAudioOutput>
#include <QList>
#include <QMediaPlayer>
#include <QNetworkAccessManager>
#include <QPointer>
#include <QTemporaryFile>
#include <QTimer>
#include <QUrl>
#include <QVideoSink>

#include <array>
#include <memory>

#include "Quiz.h"

// Plays the songs of the quiz from the AMQ servers: audio only, or video at 480 or 720 when the player wants it.
// Two players take turns: while one shows the current song, the other already downloads the next one to a temporary
// file, so it starts at once and its start point needs no network. A download that is too slow falls back to
// streaming, and the next video never replaces the current one on screen.
class QuizPlayback : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(int quality READ quality WRITE setQuality NOTIFY qualityChanged)
  Q_PROPERTY(qreal volume READ volume WRITE setVolume NOTIFY volumeChanged)
  Q_PROPERTY(bool hasVideo READ hasVideo NOTIFY hasVideoChanged)

public:
  // A song still to come is downloaded first; one already playing on the server streams at once.
  enum class Delivery { Preload, Stream };

  explicit QuizPlayback(QObject *parent = nullptr);
  ~QuizPlayback() override;

  int quality() const { return m_quality; }
  qreal volume() const { return m_volume; }
  bool hasVideo() const;
  void setQuality(int quality);
  void setVolume(qreal volume);

  Q_INVOKABLE void setVideoSink(QVideoSink *sink);

  // Starts loading the next song on the idle player.
  void load(const Quiz::Media &media, Delivery delivery = Delivery::Preload);
  // Makes the loaded song the current one and plays it.
  void playLoaded();
  void replay();
  void stop();

signals:
  void ready(int songId);
  void qualityChanged();
  void volumeChanged();
  void hasVideoChanged();

private:
  struct Candidate {
    int resolution = 0;
    QUrl url;
  };

  struct Slot {
    explicit Slot(QuizPlayback *owner);

    QMediaPlayer player;
    QAudioOutput audio;
    QTimer deadline;
    Quiz::Media media;
    QList<Candidate> candidates;
    QUrl remoteUrl;
    QPointer<QNetworkReply> download;
    std::unique_ptr<QTemporaryFile> file;
    qint64 startMs = 0;
    bool streaming = false;
    bool started = false;
    bool ready = false;
  };

  void buildCandidates(Slot &slot) const;
  void tryNextCandidate(Slot &slot);
  void startDownload(Slot &slot);
  void finishDownload(Slot &slot, QNetworkReply *reply);
  void stream(Slot &slot);
  void cancelDownload(Slot &slot);
  void clear(Slot &slot);
  void handleStatus(Slot &slot, QMediaPlayer::MediaStatus status);
  void markReady(Slot &slot);
  Slot &current() { return *m_slots[m_currentIndex]; }
  const Slot &current() const { return *m_slots[m_currentIndex]; }
  Slot &idle() { return *m_slots[1 - m_currentIndex]; }

  QNetworkAccessManager m_network;
  std::array<std::unique_ptr<Slot>, 2> m_slots;
  QVideoSink *m_sink = nullptr;
  qreal m_volume = 0.5;
  int m_currentIndex = 0;
  int m_quality = 0;
};
