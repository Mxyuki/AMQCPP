#include "SongInfo.h"

#include <QStringList>

namespace {

constexpr auto PreferredHost = "catbox";
constexpr auto PublicFileHost = "https://files.catbox.moe/";
constexpr auto SecureScheme = "https://";
constexpr auto SeasonKeyPrefix = "song_library.anime_entry.vintage.";
constexpr auto MalAnimeUrl = "https://myanimelist.net/anime/";
constexpr auto AniListAnimeUrl = "https://anilist.co/anime/";
constexpr auto KitsuAnimeUrl = "https://kitsu.app/anime/";
constexpr auto AnnAnimeUrl = "https://www.animenewsnetwork.com/encyclopedia/anime.php?id=";
// AMQ numbers anime it added itself from here on; they have no page on Anime News Network.
constexpr int FirstProxyAnnId = 1000000;

const QStringList &seasonNames() {
  static const QStringList names{QStringLiteral("winter"), QStringLiteral("spring"), QStringLiteral("summer"),
                                 QStringLiteral("fall")};
  return names;
}

const QStringList &kindCodes() {
  static const QStringList codes{QString(), QStringLiteral("OP"), QStringLiteral("ED"), QStringLiteral("INS")};
  return codes;
}

int seasonOf(const QJsonObject &vintage) {
  const QString key = vintage.value("key").toString();
  if (!key.startsWith(QLatin1String(SeasonKeyPrefix)))
    return -1;
  return static_cast<int>(seasonNames().indexOf(key.mid(static_cast<int>(qstrlen(SeasonKeyPrefix)))));
}

QString linkName(int resolution) {
  return resolution == SongInfo::Audio ? QStringLiteral("mp3") : QString::number(resolution);
}

QString vintageText(int season, int year) {
  if (year <= 0)
    return {};
  if (season < 0 || season >= seasonNames().size())
    return QString::number(year);
  QString name = seasonNames().at(season);
  name[0] = name[0].toUpper();
  return QStringLiteral("%1 %2").arg(name).arg(year);
}

}  // namespace

SongInfo SongInfo::fromReveal(const QJsonObject &songInfo) {
  SongInfo song;
  const QJsonObject names = songInfo.value("animeNames").toObject();
  const QJsonObject sites = songInfo.value("siteIds").toObject();
  song.annSongId = songInfo.value("annSongId").toInt(-1);
  song.annId = songInfo.value("annId").toInt(sites.value("annId").toInt(-1));
  song.malId = sites.value("malId").toInt();
  song.aniListId = sites.value("aniListId").toInt();
  song.kitsuId = sites.value("kitsuId").toInt();
  song.animeEnglish = names.value("english").toString();
  song.animeRomaji = names.value("romaji").toString();
  song.name = songInfo.value("songName").toString();
  song.artist = songInfo.value("artist").toString();
  song.composer = songInfo.value("composerInfo").toObject().value("name").toString();
  song.arranger = songInfo.value("arrangerInfo").toObject().value("name").toString();
  song.kind = songInfo.value("type").toInt();
  song.number = songInfo.value("typeNumber").toInt();
  song.animeType = songInfo.value("animeType").toString();
  const QJsonObject vintage = songInfo.value("vintage").toObject();
  song.year = vintage.value("data").toObject().value("year").toInt();
  song.season = seasonOf(vintage);
  song.difficulty = songInfo.value("animeDifficulty").toDouble(-1);
  song.files = filesOf(songInfo.value("videoTargetMap").toObject());
  return song;
}

SongInfo SongInfo::fromJson(const QJsonObject &json) {
  SongInfo song;
  song.annSongId = json.value("annSongId").toInt(-1);
  song.annId = json.value("annId").toInt(-1);
  song.malId = json.value("malId").toInt();
  song.aniListId = json.value("aniListId").toInt();
  song.kitsuId = json.value("kitsuId").toInt();
  song.animeEnglish = json.value("animeEnglish").toString();
  song.animeRomaji = json.value("animeRomaji").toString();
  song.name = json.value("name").toString();
  song.artist = json.value("artist").toString();
  song.composer = json.value("composer").toString();
  song.arranger = json.value("arranger").toString();
  song.kind = json.value("kind").toInt();
  song.number = json.value("number").toInt();
  song.animeType = json.value("animeType").toString();
  song.year = json.value("year").toInt();
  song.season = json.value("season").toInt(-1);
  song.difficulty = json.value("difficulty").toDouble(-1);
  song.files = filesFromJson(json.value("files").toObject());
  return song;
}

QMap<int, QString> SongInfo::filesOf(const QJsonObject &hosts) {
  QJsonObject files = hosts.value(QString::fromLatin1(PreferredHost)).toObject();
  if (files.isEmpty() && !hosts.isEmpty())
    files = hosts.begin().value().toObject();
  return filesFromJson(files);
}

QJsonObject SongInfo::filesToJson(const QMap<int, QString> &files) {
  QJsonObject json;
  for (auto it = files.begin(); it != files.end(); ++it)
    json.insert(QString::number(it.key()), it.value());
  return json;
}

QMap<int, QString> SongInfo::filesFromJson(const QJsonObject &json) {
  QMap<int, QString> files;
  for (auto it = json.begin(); it != json.end(); ++it) {
    if (!it.value().toString().isEmpty())
      files.insert(it.key().toInt(), it.value().toString());
  }
  return files;
}

QString SongInfo::fileUrl(const QString &fileName) {
  if (fileName.isEmpty() || fileName.startsWith(QLatin1String(SecureScheme)))
    return fileName;
  return QString::fromLatin1(PublicFileHost) + fileName;
}

QString SongInfo::kindCode() const {
  const QString code = kind >= 0 && kind < kindCodes().size() ? kindCodes().at(kind) : QString();
  return number > 0 && (kind == Opening || kind == Ending) ? code + QString::number(number) : code;
}

QJsonObject SongInfo::toJson() const {
  QJsonObject json{{"annSongId", annSongId}, {"annId", annId},          {"animeEnglish", animeEnglish},
                   {"animeRomaji", animeRomaji}, {"name", name},        {"artist", artist},
                   {"kind", kind},             {"number", number},      {"animeType", animeType},
                   {"year", year},             {"season", season},      {"difficulty", difficulty}};
  if (!composer.isEmpty())
    json.insert("composer", composer);
  if (!arranger.isEmpty())
    json.insert("arranger", arranger);
  if (malId > 0)
    json.insert("malId", malId);
  if (aniListId > 0)
    json.insert("aniListId", aniListId);
  if (kitsuId > 0)
    json.insert("kitsuId", kitsuId);
  if (!files.isEmpty())
    json.insert("files", filesToJson(files));
  return json;
}

QJsonObject SongInfo::toExportJson() const {
  QJsonObject links;
  for (auto it = files.begin(); it != files.end(); ++it)
    links.insert(linkName(it.key()), fileUrl(it.value()));

  QJsonObject sites;
  if (malId > 0)
    sites.insert("myAnimeList", QString::fromLatin1(MalAnimeUrl) + QString::number(malId));
  if (aniListId > 0)
    sites.insert("aniList", QString::fromLatin1(AniListAnimeUrl) + QString::number(aniListId));
  if (kitsuId > 0)
    sites.insert("kitsu", QString::fromLatin1(KitsuAnimeUrl) + QString::number(kitsuId));
  if (annId > 0 && annId < FirstProxyAnnId)
    sites.insert("animeNewsNetwork", QString::fromLatin1(AnnAnimeUrl) + QString::number(annId));

  QJsonObject json{{"annSongId", annSongId},   {"annId", annId},     {"animeEnglish", animeEnglish},
                   {"animeRomaji", animeRomaji}, {"songName", name}, {"artist", artist},
                   {"type", kindCode()},         {"links", links},   {"animeLinks", sites}};
  if (!composer.isEmpty())
    json.insert("composer", composer);
  if (!arranger.isEmpty())
    json.insert("arranger", arranger);
  if (!animeType.isEmpty())
    json.insert("animeType", animeType);
  if (const QString vintage = vintageText(season, year); !vintage.isEmpty())
    json.insert("vintage", vintage);
  if (difficulty >= 0)
    json.insert("difficulty", qRound(difficulty * 10) / 10.0);
  return json;
}
