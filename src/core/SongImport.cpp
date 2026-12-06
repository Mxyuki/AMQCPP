#include "SongImport.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QStringList>

namespace {

constexpr auto GamesFormat = "amq-client/games";
constexpr auto SongsFormat = "amq-client/songs";

const QStringList &seasonNames() {
  static const QStringList names{QStringLiteral("Winter"), QStringLiteral("Spring"), QStringLiteral("Summer"),
                                 QStringLiteral("Fall")};
  return names;
}

// "Spring 2011" → season 1, year 2011.
void readVintage(const QString &vintage, SongInfo &song) {
  const QStringList parts = vintage.split(QLatin1Char(' '), Qt::SkipEmptyParts);
  if (parts.size() != 2)
    return;
  song.season = static_cast<int>(seasonNames().indexOf(parts.first()));
  song.year = parts.last().toInt();
}

// "Opening 2", "Ending 1", "Insert Song" (AnisongDB) or "OP2", "ED1", "INS" (this app).
void readKind(const QString &type, SongInfo &song) {
  static const QRegularExpression pattern(QStringLiteral("^(Opening|Ending|Insert|OP|ED|INS)\\D*(\\d*)"));
  const QRegularExpressionMatch match = pattern.match(type);
  if (!match.hasMatch())
    return;
  const QString kind = match.captured(1);
  if (kind == QLatin1String("Opening") || kind == QLatin1String("OP"))
    song.kind = SongInfo::Opening;
  else if (kind == QLatin1String("Ending") || kind == QLatin1String("ED"))
    song.kind = SongInfo::Ending;
  else
    song.kind = SongInfo::Insert;
  song.number = match.captured(2).toInt();
}

QString fileNameOf(const QJsonValue &value) {
  return value.toString().section(QLatin1Char('/'), -1);
}

void addFile(SongInfo &song, int resolution, const QJsonValue &value) {
  const QString name = fileNameOf(value);
  if (!name.isEmpty())
    song.files.insert(resolution, name);
}

SongInfo fromAnisongDb(const QJsonObject &json) {
  SongInfo song;
  const QJsonObject sites = json.value("linked_ids").toObject();
  song.annSongId = json.value("annSongId").toInt(-1);
  song.annId = json.value("annId").toInt(-1);
  song.malId = sites.value("myanimelist").toInt();
  song.aniListId = sites.value("anilist").toInt();
  song.kitsuId = sites.value("kitsu").toInt();
  song.animeEnglish = json.value("animeENName").toString();
  song.animeRomaji = json.value("animeJPName").toString();
  song.name = json.value("songName").toString();
  song.artist = json.value("songArtist").toString();
  song.composer = json.value("songComposer").toString();
  song.arranger = json.value("songArranger").toString();
  song.animeType = json.value("animeType").toString();
  song.difficulty = json.value("songDifficulty").toDouble(-1);
  readKind(json.value("songType").toString(), song);
  readVintage(json.value("animeVintage").toString(), song);
  addFile(song, SongInfo::Audio, json.value("audio"));
  addFile(song, SongInfo::LowVideo, json.value("MQ"));
  addFile(song, SongInfo::HighVideo, json.value("HQ"));
  return song;
}

// One song of this app's exports (SongInfo::toExportJson).
SongInfo fromExport(const QJsonObject &json) {
  SongInfo song;
  song.annSongId = json.value("annSongId").toInt(-1);
  song.annId = json.value("annId").toInt(-1);
  song.animeEnglish = json.value("animeEnglish").toString();
  song.animeRomaji = json.value("animeRomaji").toString();
  song.name = json.value("songName").toString();
  song.artist = json.value("artist").toString();
  song.composer = json.value("composer").toString();
  song.arranger = json.value("arranger").toString();
  song.animeType = json.value("animeType").toString();
  song.difficulty = json.value("difficulty").toDouble(-1);
  readKind(json.value("type").toString(), song);
  readVintage(json.value("vintage").toString(), song);
  const QJsonObject links = json.value("links").toObject();
  addFile(song, SongInfo::Audio, links.value("mp3"));
  addFile(song, SongInfo::LowVideo, links.value(QString::number(SongInfo::LowVideo)));
  addFile(song, SongInfo::HighVideo, links.value(QString::number(SongInfo::HighVideo)));
  return song;
}

SongInfo fromEntry(const QJsonValue &entry) {
  if (entry.isDouble()) {
    SongInfo song;
    song.annSongId = entry.toInt(-1);
    return song;
  }
  const QJsonObject json = entry.toObject();
  return json.contains("animeENName") || json.contains("songType") ? fromAnisongDb(json) : fromExport(json);
}

QJsonArray songsOf(const QJsonObject &document) {
  const QString format = document.value("format").toString();
  if (format == QLatin1String(SongsFormat))
    return document.value("songs").toArray();
  if (format != QLatin1String(GamesFormat))
    return {};
  QJsonArray songs;
  for (const QJsonValue &game : document.value("games").toArray()) {
    for (const QJsonValue &song : game.toObject().value("songs").toArray())
      songs.append(song);
  }
  return songs;
}

}  // namespace

QList<SongInfo> SongImport::parse(const QByteArray &json) {
  const QJsonDocument document = QJsonDocument::fromJson(json);
  const QJsonArray entries = document.isArray() ? document.array() : songsOf(document.object());
  QList<SongInfo> songs;
  for (const QJsonValue &entry : entries) {
    const SongInfo song = fromEntry(entry);
    if (song.annSongId >= 0)
      songs.append(song);
  }
  return songs;
}
