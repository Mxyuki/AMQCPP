#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

#include <QAudioOutput>
#include <QList>
#include <QMediaPlayer>
#include <QUrl>
#include <QVideoSink>

#include <array>
#include <memory>

#include "Quiz.h"

// Plays the songs of the quiz from the AMQ servers: audio only, or video at 480 or 720 when the player wants it.
// Two players take turns: while one shows the current song, the other already loads the next one, so the next video
// never replaces the current one on screen.
class QuizPlayback : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(int quality READ quality WRITE setQuality NOTIFY qualityChanged)
  Q_PROPERTY(qreal volume READ volume WRITE setVolume NOTIFY volumeChanged)
  Q_PROPERTY(bool hasVideo READ hasVideo NOTIFY hasVideoChanged)

public:
  explicit QuizPlayback(QObject *parent = nullptr);
  ~QuizPlayback() override;

  int quality() const { return m_quality; }
  qreal volume() const { return m_volume; }
  bool hasVideo() const;
  void setQuality(int quality);
  void setVolume(qreal volume);

  Q_INVOKABLE void setVideoSink(QVideoSink *sink);

  // Starts loading the next song on the idle player.
  void load(const Quiz::Media &media);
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
    Quiz::Media media;
    QList<Candidate> candidates;
    qint64 startMs = 0;
    bool started = false;
    bool ready = false;
  };

  void buildCandidates(Slot &slot) const;
  void tryNextCandidate(Slot &slot);
  void handleStatus(Slot &slot, QMediaPlayer::MediaStatus status);
  void markReady(Slot &slot);
  Slot &current() { return *m_slots[m_currentIndex]; }
  const Slot &current() const { return *m_slots[m_currentIndex]; }
  Slot &idle() { return *m_slots[1 - m_currentIndex]; }

  std::array<std::unique_ptr<Slot>, 2> m_slots;
  QVideoSink *m_sink = nullptr;
  qreal m_volume = 0.5;
  int m_currentIndex = 0;
  int m_quality = 0;
};
