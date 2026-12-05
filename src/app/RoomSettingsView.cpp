#include "RoomSettingsView.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonObject>
#include <QVariantMap>

// Inside the namespace, so lupdate files its tr() calls under the context translate() looks them up in.
namespace RoomSettingsView {
namespace {

QString tr(const char *text) {
  return QCoreApplication::translate("RoomSettingsView", text);
}

struct Row {
  QString label;
  QString value;
};

using Rows = QList<Row>;

QVariantMap sectionOf(const QString &title, const Rows &rows) {
  QVariantList list;
  for (const Row &row : rows) {
    if (!row.value.isEmpty())
      list.append(QVariantMap{{"label", row.label}, {"value", row.value}});
  }
  return {{"title", title}, {"rows", list}};
}

QString yesNo(bool value) {
  return value ? tr("Yes") : tr("No");
}

QString rangeText(const QJsonArray &range, const QString &suffix = {}) {
  return QStringLiteral("%1-%2%3").arg(range.at(0).toInt()).arg(range.at(1).toInt()).arg(suffix);
}

// Settings that come either as one fixed value or as a random range.
QString fixedOrRandom(const QJsonObject &setting, const QString &unit) {
  if (setting.value("randomOn").toBool())
    return tr("Random %1").arg(rangeText(setting.value("randomValue").toArray(), unit));
  return QStringLiteral("%1%2").arg(setting.value("standardValue").toInt()).arg(unit);
}

QString enabledNames(const QJsonObject &flags, const QList<QPair<QString, QString>> &names) {
  QStringList selected;
  for (const auto &[key, label] : names) {
    if (flags.value(key).toBool())
      selected.append(label);
  }
  return selected.join(QStringLiteral(", "));
}

QString modeText(Room::Mode mode) {
  switch (mode) {
    case Room::Mode::Community: return tr("Community quiz");
    case Room::Mode::BattleRoyale: return tr("Battle royale");
    case Room::Mode::Hint: return tr("Hint");
    case Room::Mode::LastManStanding: return tr("Last man standing");
    case Room::Mode::QuickDraw: return tr("Quick draw");
    case Room::Mode::BossFight: return tr("Boss fight");
    case Room::Mode::Awards: return tr("AMQ Awards");
    default: return tr("Standard");
  }
}

QString songSelectionText(const QJsonObject &selection) {
  const QJsonObject counts = selection.value("advancedValue").toObject();
  if (selection.value("advancedOn").toBool()) {
    return tr("Custom: %1 watched, %2 unwatched, %3 random")
        .arg(counts.value("watched").toInt())
        .arg(counts.value("unwatched").toInt())
        .arg(counts.value("random").toInt());
  }
  switch (selection.value("standardValue").toInt()) {
    case 1: return tr("Random");
    case 2: return tr("Mix");
    case 3: return tr("Watched");
    default: return {};
  }
}

QString songTypesText(const QJsonObject &songType) {
  const QJsonObject counts = songType.value("advancedValue").toObject();
  const QJsonObject enabled = songType.value("standardValue").toObject();
  QStringList parts;
  const auto add = [&](const char *key, const QString &label) {
    if (!enabled.value(QLatin1String(key)).toBool())
      return;
    const int count = counts.value(QLatin1String(key)).toInt();
    parts.append(count > 0 ? QStringLiteral("%1 %2").arg(label).arg(count) : label);
  };
  add("openings", tr("Openings"));
  add("endings", tr("Endings"));
  add("inserts", tr("Inserts"));
  if (counts.value("random").toInt() > 0)
    parts.append(tr("%1 random").arg(counts.value("random").toInt()));
  return parts.join(QStringLiteral(", "));
}

QString popularityText(const QJsonObject &popularity) {
  if (popularity.value("advancedOn").toBool())
    return tr("%1% liked").arg(rangeText(popularity.value("advancedValue").toArray()));
  return enabledNames(popularity.value("standardValue").toObject(),
                      {{"liked", tr("Liked")}, {"mixed", tr("Mixed")}, {"disliked", tr("Disliked")}});
}

QString ranged(const QJsonObject &setting) {
  if (setting.value("advancedOn").toBool()) {
    const QJsonArray flags = setting.value("advancedValue").toArray();
    if (flags.size() > 2 && flags.at(0).isBool())
      return tr("Custom");
    return rangeText(flags);
  }
  return setting.value("standardValue").isArray() ? rangeText(setting.value("standardValue").toArray()) : QString();
}

QString namesOf(const QJsonValue &values) {
  QStringList names;
  for (const QJsonValue &value : values.toArray())
    names.append(value.isObject() ? value.toObject().value("name").toString() : value.toString());
  return names.join(QStringLiteral(", "));
}

QString answeringText(int mode) {
  switch (mode) {
    case 2: return tr("Typing or multiple choice");
    case 3: return tr("Multiple choice");
    default: return tr("Typing");
  }
}

QString scoringText(const QJsonObject &settings) {
  switch (settings.value("scoreType").toInt()) {
    case 2: return tr("Hint");
    case 3: return tr("Speed");
    case 4: return tr("Lives (%1)").arg(settings.value("lives").toInt());
    case 5: return tr("Boss");
    default: return tr("Count");
  }
}

QString modifiersText(const QJsonObject &modifiers) {
  return enabledNames(modifiers, {{"skipGuessing", tr("Skip guessing")},
                                  {"skipReplay", tr("Skip results")},
                                  {"queueing", tr("Queueing")},
                                  {"quizJoin", tr("Join mid-game")},
                                  {"duplicates", tr("Duplicate shows")},
                                  {"rebroadcastSongs", tr("Rebroadcast songs")},
                                  {"dubSongs", tr("Dub songs")},
                                  {"fullSongRange", tr("Full song range")},
                                  {"lootDropping", tr("Loot dropping")}});
}

QString vintageText(const QJsonObject &vintage) {
  const QJsonObject standard = vintage.value("standardValue").toObject();
  const QString years = rangeText(standard.value("years").toArray());
  const QJsonArray seasons = standard.value("seasons").toArray();
  static const QStringList seasonNames{tr("Winter"), tr("Spring"), tr("Summer"), tr("Fall")};
  const int first = seasons.at(0).toInt();
  const int last = seasons.at(1).toInt(3);
  if (first == 0 && last == 3)
    return years;
  return tr("%1, %2 to %3").arg(years, seasonNames.value(first), seasonNames.value(last));
}

}  // namespace

QString difficultyText(const Room::Difficulty &difficulty) {
  if (difficulty.isRange && difficulty.low <= 0 && difficulty.high >= 100)
    return tr("All difficulties");
  if (difficulty.isRange)
    return tr("%1% correct guesses").arg(QStringLiteral("%1-%2").arg(difficulty.low).arg(difficulty.high));
  if (difficulty.allLevels)
    return tr("All difficulties");
  static const QHash<QString, QString> names{{"beginner", tr("Beginner")}, {"easy", tr("Easy")}, {"medium", tr("Medium")},
                                             {"hard", tr("Hard")}, {"expert", tr("Expert")}};
  QStringList levels;
  for (const QString &level : difficulty.levels)
    levels.append(names.value(level));
  return levels.join(QStringLiteral(", "));
}

QString songKindsText(const Room::SongKinds &kinds) {
  QStringList parts;
  if (kinds.openings)
    parts.append(QStringLiteral("OP"));
  if (kinds.endings)
    parts.append(QStringLiteral("ED"));
  if (kinds.inserts)
    parts.append(QStringLiteral("INS"));
  return parts.join(QStringLiteral(" · "));
}

QVariantList sections(const Room &room) {
  const QJsonObject &s = room.settings;
  const QJsonObject guess = s.value("guessMode").toObject();

  const Rows general{{tr("Mode"), modeText(room.mode)},
                     {tr("Players"), QString::number(room.capacity)},
                     {tr("Private room"), yesNo(room.isPrivate)},
                     {tr("Team size"), room.teamSize > 1 ? tr("Teams of %1").arg(room.teamSize) : tr("Solo")}};

  const Rows songs{{tr("Number of songs"), QString::number(room.songCount)},
                   {tr("Song types"), songTypesText(s.value("songType").toObject())},
                   {tr("Song selection"), songSelectionText(s.value("songSelection").toObject())},
                   {tr("Opening styles"), enabledNames(s.value("openingCategories").toObject(),
                                                      {{"standard", tr("Standard")}, {"instrumental", tr("Instrumental")},
                                                       {"chanting", tr("Chanting")}, {"character", tr("Character")}})},
                   {tr("Ending styles"), enabledNames(s.value("endingCategories").toObject(),
                                                     {{"standard", tr("Standard")}, {"instrumental", tr("Instrumental")},
                                                      {"chanting", tr("Chanting")}, {"character", tr("Character")}})},
                   {tr("Insert styles"), enabledNames(s.value("insertCategories").toObject(),
                                                     {{"standard", tr("Standard")}, {"instrumental", tr("Instrumental")},
                                                      {"chanting", tr("Chanting")}, {"character", tr("Character")}})}};

  const QJsonObject speed = s.value("playbackSpeed").toObject();
  const Rows timing{{tr("Guess time"), fixedOrRandom(s.value("guessTime").toObject(), tr(" s"))},
                    {tr("Extra guess time"), fixedOrRandom(s.value("extraGuessTime").toObject(), tr(" s"))},
                    {tr("Sample point"), fixedOrRandom(s.value("samplePoint").toObject(), tr("%"))},
                    {tr("Playback speed"), speed.value("randomOn").toBool() ? tr("Random")
                                                                              : QStringLiteral("x%1").arg(speed.value("standardValue").toDouble(1))}};

  const Rows filters{{tr("Song difficulty"), difficultyText(room.difficulty())},
                     {tr("Song popularity"), popularityText(s.value("songPopularity").toObject())},
                     {tr("Anime score"), ranged(s.value("animeScore").toObject())},
                     {tr("Player score"), ranged(s.value("playerScore").toObject())},
                     {tr("Anime popularity"), ranged(s.value("animePopularity").toObject())},
                     {tr("Vintage"), vintageText(s.value("vintage").toObject())},
                     {tr("Anime types"), enabledNames(s.value("type").toObject(), {{"tv", tr("TV")}, {"movie", tr("Movie")},
                                                                                     {"ova", tr("OVA")}, {"ona", tr("ONA")},
                                                                                     {"special", tr("Special")}})},
                     {tr("Genres"), namesOf(s.value("genre"))},
                     {tr("Tags"), namesOf(s.value("tags"))}};

  const Rows rules{{tr("Answering"), answeringText(s.value("answeringMode").toInt())},
                   {tr("Scoring"), scoringText(s)},
                   {tr("Show selection"), s.value("showSelection").toInt() == 2 ? tr("Looting") : tr("Auto")},
                   {tr("Guess mode"), enabledNames(guess, {{"song", tr("Song")}, {"blurVideo", tr("Blurred video")},
                                                           {"tinyVideo", tr("Tiny video")}})},
                   {tr("Modifiers"), modifiersText(s.value("modifiers").toObject())}};

  return {sectionOf(tr("Room"), general), sectionOf(tr("Songs"), songs), sectionOf(tr("Timing"), timing),
          sectionOf(tr("Difficulty and filters"), filters), sectionOf(tr("Rules"), rules)};
}

}  // namespace RoomSettingsView
