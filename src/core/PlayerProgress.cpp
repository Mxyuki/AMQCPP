#include "PlayerProgress.h"

#include <QJsonArray>
#include <QJsonValue>

namespace {

constexpr auto XpCreditChange = "xp credit change";
constexpr auto QuizXpCreditGain = "quiz xp credit gain";
constexpr auto TicketUpdate = "ticket update";
constexpr auto NoteUpdate = "note update";
constexpr auto TicketRollResult = "ticket roll result";
constexpr auto UnlockAvatar = "unlock avatar";

void readIfPresent(const QJsonObject &data, const char *key, int &target) {
  const QJsonValue value = data.value(QLatin1String(key));
  if (value.isDouble())
    target = value.toInt();
}

}  // namespace

PlayerProgress PlayerProgress::fromLogin(const QJsonObject &login) {
  PlayerProgress progress;
  progress.level = login.value("level").toInt();
  progress.readXp(login.value("xpInfo").toObject());
  progress.tickets = login.value("tickets").toInt();
  progress.avatarTokens = login.value("avatarTokens").toInt();
  progress.notes = login.value("credits").toInt();
  progress.rhythm = login.value("rhythm").toInt();
  return progress;
}

void PlayerProgress::readXp(const QJsonObject &xpInfo) {
  xpIntoLevel = xpInfo.value("xpIntoLevel").toInt();
  xpForLevel = xpInfo.value("xpForLevel").toInt();
  lastGain = xpInfo.value("lastGain").toInt();
}

// The quiz reward names the notes "credit", the menu's update "credits", and the note shop "notes".
bool PlayerProgress::apply(const QString &command, const QJsonObject &data) {
  if (command == QLatin1String(XpCreditChange) || command == QLatin1String(QuizXpCreditGain)) {
    readXp(data.value("xpInfo").toObject());
    readIfPresent(data, "level", level);
    readIfPresent(data, "credits", notes);
    readIfPresent(data, "credit", notes);
    readIfPresent(data, "tickets", tickets);
    return true;
  }
  if (command == QLatin1String(TicketUpdate)) {
    readIfPresent(data, "tickets", tickets);
    readIfPresent(data, "avatarTokens", avatarTokens);
    return true;
  }
  if (command == QLatin1String(TicketRollResult)) {
    readIfPresent(data, "ticketCount", tickets);
    readIfPresent(data, "avatarTokens", avatarTokens);
    for (const QJsonValue &reward : data.value("rewardList").toArray())
      rhythm += reward.toObject().value("rhythm").toInt();
    return true;
  }
  // A purchase reports what is left; an unlock won by a ticket roll leaves the purse alone.
  if (command == QLatin1String(UnlockAvatar)) {
    if (data.value("succ").toBool() && !data.value("ticketReward").toBool()) {
      readIfPresent(data, "creditsLeft", notes);
      readIfPresent(data, "rhythmLeft", rhythm);
    }
    return true;
  }
  if (command == QLatin1String(NoteUpdate)) {
    readIfPresent(data, "notes", notes);
    return true;
  }
  return false;
}
