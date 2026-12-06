#pragma once

#include <QObject>
#include <QSortFilterProxyModel>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <QElapsedTimer>
#include <QJsonObject>
#include <QJsonValue>
#include <QSet>
#include <QStringList>

#include <optional>

#include "AnswerSuggestions.h"
#include "GameHistory.h"
#include "Quiz.h"
#include "QuizPlayback.h"
#include "QuizPlayerFilter.h"
#include "QuizPlayerModel.h"
#include "SongRecords.h"
#include "TeamPalette.h"

// The quiz screen's brain: round state, the countdown, answers and scores, the skip and return-to-lobby votes, the
// pause, the answer suggestions, and the song playing in the background.
class QuizController : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Created in C++")
  Q_PROPERTY(bool active READ active NOTIFY changed)
  Q_PROPERTY(QString phase READ phase NOTIFY changed)
  Q_PROPERTY(int songNumber READ songNumber NOTIFY changed)
  Q_PROPERTY(int songTotal READ songTotal NOTIFY changed)
  Q_PROPERTY(qreal secondsLeft READ secondsLeft NOTIFY countdownChanged)
  Q_PROPERTY(qreal guessSeconds READ guessSeconds NOTIFY changed)
  Q_PROPERTY(bool isSpectator READ isSpectator NOTIFY changed)
  Q_PROPERTY(bool isHost READ isHost NOTIFY changed)
  Q_PROPERTY(bool canAnswer READ canAnswer NOTIFY changed)
  Q_PROPERTY(QString myAnswer READ myAnswer NOTIFY changed)
  Q_PROPERTY(bool showVideo READ showVideo NOTIFY changed)
  Q_PROPERTY(bool canSkip READ canSkip NOTIFY changed)
  Q_PROPERTY(bool canJoinGame READ canJoinGame NOTIFY changed)
  Q_PROPERTY(bool joiningGame READ joiningGame NOTIFY changed)
  Q_PROPERTY(bool skipVoted READ skipVoted NOTIFY changed)
  Q_PROPERTY(bool returnVoteActive READ returnVoteActive NOTIFY changed)
  Q_PROPERTY(bool returnVotePending READ returnVotePending NOTIFY changed)
  Q_PROPERTY(qreal returnVoteSeconds READ returnVoteSeconds NOTIFY changed)
  Q_PROPERTY(bool canAskToReturn READ canAskToReturn NOTIFY changed)
  Q_PROPERTY(bool paused READ paused NOTIFY changed)
  Q_PROPERTY(bool canPause READ canPause NOTIFY changed)
  Q_PROPERTY(bool canResume READ canResume NOTIFY changed)
  Q_PROPERTY(bool resuming READ resuming NOTIFY changed)
  Q_PROPERTY(int selfTeam READ selfTeam NOTIFY changed)
  Q_PROPERTY(QVariantMap song READ song NOTIFY changed)
  Q_PROPERTY(int groupCount READ groupCount NOTIFY changed)
  Q_PROPERTY(int selfGroup READ selfGroup NOTIFY changed)
  Q_PROPERTY(int viewedGroup READ viewedGroup NOTIFY changed)
  Q_PROPERTY(bool daily READ daily NOTIFY changed)
  Q_PROPERTY(bool themed READ themed NOTIFY changed)
  Q_PROPERTY(QString themedTeamCode READ themedTeamCode NOTIFY changed)
  Q_PROPERTY(bool themedTeamHost READ themedTeamHost NOTIFY changed)
  Q_PROPERTY(bool themedTeamPublic READ themedTeamPublic NOTIFY changed)
  Q_PROPERTY(bool hintsShown READ hintsShown NOTIFY changed)
  Q_PROPERTY(int songValue READ songValue NOTIFY changed)
  Q_PROPERTY(QVariantList hints READ hints NOTIFY changed)
  Q_PROPERTY(QString nameHint READ nameHint NOTIFY changed)
  Q_PROPERTY(QVariantMap infoHint READ infoHint NOTIFY changed)
  Q_PROPERTY(QString videoHint READ videoHint NOTIFY changed)
  Q_PROPERTY(QVariantList choices READ choices NOTIFY changed)
  Q_PROPERTY(bool livesMode READ livesMode NOTIFY changed)
  Q_PROPERTY(int maxLives READ maxLives NOTIFY changed)
  Q_PROPERTY(int seatPage READ seatPage NOTIFY changed)
  Q_PROPERTY(int seatPageCount READ seatPageCount NOTIFY changed)
  Q_PROPERTY(QuizPlayerFilter *seats READ seats CONSTANT)
  Q_PROPERTY(QuizPlayerModel *players READ players CONSTANT)
  Q_PROPERTY(QuizPlayerFilter *stage READ stage CONSTANT)
  Q_PROPERTY(QSortFilterProxyModel *scoreboard READ scoreboard CONSTANT)
  Q_PROPERTY(QuizPlayerFilter *friendBoard READ friendBoard CONSTANT)
  Q_PROPERTY(QuizPlayback *playback READ playback CONSTANT)

public:
  explicit QuizController(QObject *parent = nullptr);

  bool active() const { return m_quiz.has_value(); }
  QString phase() const;
  int songNumber() const { return m_quiz ? m_quiz->songNumber : 0; }
  int songTotal() const { return m_quiz ? m_quiz->songTotal : 0; }
  qreal secondsLeft() const { return m_secondsLeft; }
  qreal guessSeconds() const { return m_quiz ? m_quiz->guessSeconds : 0; }
  bool isSpectator() const { return m_spectator; }
  bool isHost() const { return m_host; }
  bool canAnswer() const;
  QString myAnswer() const { return m_myAnswer; }
  bool showVideo() const;
  bool canSkip() const;
  bool skipVoted() const { return m_skipVoted; }
  bool canJoinGame() const { return m_quiz && m_spectator && m_quiz->quizJoin && !m_quiz->joiningGame; }
  bool joiningGame() const { return m_quiz && m_quiz->joiningGame; }
  bool returnVoteActive() const { return m_quiz && m_quiz->returnVoteActive; }
  bool returnVotePending() const { return returnVoteActive() && !m_spectator && !m_returnVoted; }
  qreal returnVoteSeconds() const { return m_quiz ? m_quiz->returnVoteSeconds : 0; }
  bool canAskToReturn() const { return m_host && m_quiz && !m_quiz->returnVoteActive; }
  bool paused() const { return m_quiz && m_quiz->paused; }
  bool canPause() const { return m_host && !m_spectator && m_quiz && !m_quiz->paused && !resuming(); }
  bool canResume() const { return paused() && !m_spectator; }
  bool resuming() const { return m_resumeCountdown.isActive(); }
  int selfTeam() const { return m_quiz ? m_quiz->teamOf(m_selfName) : 0; }
  QVariantMap song() const;
  int groupCount() const { return m_quiz ? m_quiz->groupCount() : 0; }
  int selfGroup() const { return m_quiz ? m_quiz->selfGroup() : 0; }
  int viewedGroup() const;
  bool daily() const { return m_quiz && m_quiz->isDaily(); }
  bool themed() const { return m_quiz && m_quiz->isThemed(); }
  QString themedTeamCode() const;
  bool themedTeamHost() const { return m_quiz && m_quiz->themedTeam && m_quiz->themedTeam->isHost; }
  bool themedTeamPublic() const { return m_quiz && m_quiz->themedTeam && m_quiz->themedTeam->isPublic; }
  // The hint buttons are there while the player can still answer in a hint room.
  bool hintsShown() const;
  int songValue() const { return m_quiz ? m_quiz->hint.songValue : 0; }
  QVariantList hints() const;
  QString nameHint() const { return m_quiz ? m_quiz->hint.animeName : QString(); }
  QVariantMap infoHint() const;
  // "tiny" or "blur" once the video hint is bought: the video then shows during the guessing.
  QString videoHint() const;
  QVariantList choices() const;
  bool livesMode() const { return m_quiz && m_quiz->rules.livesMode(); }
  int maxLives() const { return m_quiz ? m_quiz->rules.lives : 0; }
  // The full avatars show a page of seats at a time: the player's own page unless another was picked.
  int seatPage() const;
  int seatPageCount() const { return static_cast<int>(m_seatPages.size()); }
  QuizPlayerFilter *seats() { return &m_seats; }
  QuizPlayerModel *players() { return &m_players; }
  QuizPlayerFilter *stage() { return &m_stage; }
  QSortFilterProxyModel *scoreboard() { return &m_scoreboard; }
  QuizPlayerFilter *friendBoard() { return &m_friendBoard; }
  QuizPlayback *playback() { return &m_playback; }

  Q_INVOKABLE void submitAnswer(const QString &text);
  Q_INVOKABLE QStringList suggest(const QString &query) const;
  Q_INVOKABLE void toggleSkip();
  Q_INVOKABLE void useHint(int hintId);
  Q_INVOKABLE void joinGame();
  Q_INVOKABLE void voteReturn(bool accept);
  Q_INVOKABLE void askToReturn();
  Q_INVOKABLE void pause();
  Q_INVOKABLE void resume();
  // Shows this group of a big game; the player's own group is then followed when they move.
  Q_INVOKABLE void viewGroup(int group);
  Q_INVOKABLE void showSeatPage(int page);
  Q_INVOKABLE void setUpThemedTeam();
  Q_INVOKABLE void toggleThemedTeamPublic();

  void setSelfName(const QString &name) { m_selfName = name; }
  void setAutoSkip(bool afterAnswer, bool duringReveal);
  void setRoomName(const QString &name) { m_roomName = name; }
  void setGameMode(const QString &mode) { m_gameMode = mode; }
  void setRoomSettings(const QJsonObject &settings) { m_roomSettings = settings; }
  void setFriends(const QSet<QString> &names) { m_players.setFriends(names); }
  void begin(const QJsonObject &starting, bool spectator, bool host, bool skipGuessing, bool skipReplay,
             const TeamPalette &palette);
  void resume(const QJsonObject &joined, bool host, bool skipGuessing, bool skipReplay, const TeamPalette &palette);
  void handleCommand(const QString &name, const QJsonValue &data);
  bool isSelfPlayer(int gamePlayerId) const;
  void reset();
  // Fetches the anime names for the answer suggestions, or only what changed since the cached list.
  void requestNames();

signals:
  void commandRequested(const QString &type, const QString &command, const QJsonObject &data);
  void finished(const QJsonObject &lobbyInfo);
  void changed();
  void countdownChanged();
  // A game ended (finished or left) with at least one song revealed.
  void gameRecorded(const GameHistory::Game &game);
  // A song was revealed; it counts for the player's records only when they were playing it.
  void songRevealed(const SongRecords::Play &play, bool counted);

private:
  void request(const QString &command, const QJsonObject &data = {});
  void refresh();
  void tick();
  void onReveal();
  void voteSkip();
  void startRecord();
  void recordSong();
  const Quiz::Player *selfPlayer() const;
  void splitSeats();
  int otherPlayerCount() const;
  void startCountdown(qreal elapsedSeconds);
  void onMediaReady(int songId);
  void receiveNames(const QString &message, const QJsonObject &data);
  void loadNameCache();
  void saveNameCache() const;
  void startGame(bool spectator, bool host, bool skipGuessing, bool skipReplay, const TeamPalette &palette);

  std::optional<Quiz> m_quiz;
  QuizPlayerModel m_players;
  QuizPlayerFilter m_stage;
  QuizPlayerFilter m_seats;
  QList<QList<int>> m_seatPages;
  // -1 follows the player's own page.
  int m_pickedSeatPage = -1;
  QSortFilterProxyModel m_scoreboard;
  QuizPlayerFilter m_friendBoard;
  QuizPlayback m_playback;
  AnswerSuggestions m_names;
  TeamPalette m_palette;
  QTimer m_countdown;
  QTimer m_autoSkipDelay;
  QTimer m_resumeCountdown;
  QElapsedTimer m_roundClock;
  QString m_selfName;
  QString m_myAnswer;
  std::optional<Quiz::Media> m_queuedNext;
  std::optional<GameHistory::Game> m_record;
  QString m_roomName;
  QString m_gameMode;
  QJsonObject m_roomSettings;
  // 0 follows the player's own group.
  int m_pickedGroup = 0;
  qreal m_secondsLeft = 0;
  qreal m_elapsedOffset = 0;
  bool m_resumePlayback = false;
  bool m_spectator = false;
  bool m_host = false;
  bool m_skipVoted = false;
  bool m_returnVoted = false;
  bool m_autoSkipAfterAnswer = false;
  bool m_autoSkipDuringReveal = false;
};
