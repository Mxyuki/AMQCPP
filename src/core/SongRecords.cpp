#include "SongRecords.h"

#include <QJsonArray>
#include <QJsonDocument>

#include <algorithm>

namespace {

constexpr auto ExportFormat = "amq-client/songs";
constexpr int ExportVersion = 1;
constexpr int Percent = 100;

QJsonObject tallyToJson(const SongRecords::Tally &tally) {
  return {{"plays", tally.plays}, {"correct", tally.correct}};
}

SongRecords::Tally tallyFromJson(const QJsonObject &json) {
  return {json.value("plays").toInt(), json.value("correct").toInt()};
}

QJsonObject answerToJson(const SongRecords::Answer &answer) {
  return {{"played", answer.played.toUTC().toString(Qt::ISODate)},
          {"answer", answer.text},
          {"correct", answer.correct}};
}

SongRecords::Answer answerFromJson(const QJsonObject &json) {
  return {QDateTime::fromString(json.value("played").toString(), Qt::ISODate), json.value("answer").toString(),
          json.value("correct").toBool()};
}

QJsonObject recordToJson(const SongRecords::Record &record) {
  QJsonArray answers;
  for (const SongRecords::Answer &answer : record.answers)
    answers.append(answerToJson(answer));
  return {{"song", record.song.toJson()},
          {"solo", tallyToJson(record.solo)},
          {"shared", tallyToJson(record.shared)},
          {"fewestOthers", record.fewestOthers},
          {"listStatus", record.listStatus},
          {"lastPlayed", record.lastPlayed.toUTC().toString(Qt::ISODate)},
          {"answers", answers}};
}

SongRecords::Record recordFromJson(const QJsonObject &json) {
  SongRecords::Record record;
  record.song = SongInfo::fromJson(json.value("song").toObject());
  record.solo = tallyFromJson(json.value("solo").toObject());
  record.shared = tallyFromJson(json.value("shared").toObject());
  record.fewestOthers = json.value("fewestOthers").toInt(-1);
  record.listStatus = json.value("listStatus").toInt();
  record.lastPlayed = QDateTime::fromString(json.value("lastPlayed").toString(), Qt::ISODate);
  for (const QJsonValue &answer : json.value("answers").toArray())
    record.answers.append(answerFromJson(answer.toObject()));
  return record;
}

}  // namespace

int SongRecords::Record::recentCorrect() const {
  return static_cast<int>(
      std::count_if(answers.begin(), answers.end(), [](const Answer &answer) { return answer.correct; }));
}

int SongRecords::Record::recentRate() const {
  return answers.isEmpty() ? -1 : recentCorrect() * Percent / static_cast<int>(answers.size());
}

SongRecords SongRecords::fromJson(const QByteArray &json) {
  SongRecords records;
  const QJsonObject document = QJsonDocument::fromJson(json).object();
  for (const QJsonValue &entry : document.value("songs").toArray()) {
    const Record record = recordFromJson(entry.toObject());
    if (record.song.annSongId >= 0)
      records.m_records.insert(record.song.annSongId, record);
  }
  const QJsonObject files = document.value("files").toObject();
  for (auto it = files.begin(); it != files.end(); ++it)
    records.m_files.insert(it.key().toInt(), SongInfo::filesFromJson(it.value().toObject()));
  return records;
}

QByteArray SongRecords::toJson() const {
  QJsonArray songs;
  for (const Record &record : m_records)
    songs.append(recordToJson(record));
  QJsonObject files;
  for (auto it = m_files.begin(); it != m_files.end(); ++it)
    files.insert(QString::number(it.key()), SongInfo::filesToJson(it.value()));
  return QJsonDocument(QJsonObject{{"songs", songs}, {"files", files}}).toJson(QJsonDocument::Compact);
}

QJsonObject SongRecords::exportSong(const SongInfo &song, const Record *record) {
  QJsonObject json = song.toExportJson();
  if (!record)
    return json;
  QJsonArray answers;
  for (const Answer &answer : record->answers)
    answers.append(answerToJson(answer));
  json.insert("solo", tallyToJson(record->solo));
  json.insert("withOthers", tallyToJson(record->shared));
  json.insert("lastAnswers", answers);
  if (record->recentRate() >= 0)
    json.insert("recentRate", record->recentRate());
  json.insert("lastPlayed", record->lastPlayed.toUTC().toString(Qt::ISODate));
  return json;
}

QByteArray SongRecords::exportList(const QList<QJsonObject> &songs) {
  QJsonArray list;
  for (const QJsonObject &song : songs)
    list.append(song);
  const QJsonObject document{{"format", ExportFormat}, {"version", ExportVersion}, {"songs", list}};
  return QJsonDocument(document).toJson(QJsonDocument::Indented);
}

const SongRecords::Record *SongRecords::find(int annSongId) const {
  const auto it = m_records.constFind(annSongId);
  return it == m_records.constEnd() ? nullptr : &it.value();
}

void SongRecords::add(const Play &play) {
  if (play.song.annSongId < 0)
    return;
  Record &record = m_records[play.song.annSongId];
  const QMap<int, QString> knownFiles = record.song.files;
  record.song = play.song;
  if (record.song.files.isEmpty())
    record.song.files = knownFiles.isEmpty() ? m_files.value(play.song.annSongId) : knownFiles;
  m_files.remove(play.song.annSongId);

  Tally &tally = play.others == 0 ? record.solo : record.shared;
  ++tally.plays;
  if (play.correct)
    ++tally.correct;
  record.fewestOthers = record.fewestOthers < 0 ? play.others : std::min(record.fewestOthers, play.others);
  record.listStatus = play.listStatus;
  record.lastPlayed = play.played;
  if (play.others > 0)
    return;
  record.answers.prepend({play.played, play.answer, play.correct});
  if (record.answers.size() > KeptAnswers)
    record.answers.removeLast();
}

void SongRecords::rememberFiles(int annSongId, const QMap<int, QString> &files) {
  if (files.isEmpty())
    return;
  if (const auto it = m_records.find(annSongId); it != m_records.end())
    it->song.files = files;
  else
    m_files.insert(annSongId, files);
}

QMap<int, QString> SongRecords::filesOf(int annSongId) const {
  if (const Record *record = find(annSongId); record && !record->song.files.isEmpty())
    return record->song.files;
  return m_files.value(annSongId);
}

void SongRecords::clear() {
  m_records.clear();
  m_files.clear();
}
