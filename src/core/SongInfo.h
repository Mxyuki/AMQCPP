#pragma once

#include <QJsonObject>
#include <QMap>
#include <QString>

// One song as the reveal describes it: the anime, the song, its ids on AMQ and on the list sites, and its files.
struct SongInfo {
  enum Kind { Opening = 1, Ending = 2, Insert = 3 };
  // The files of the song by resolution: 0 is the mp3, 480 and 720 are videos.
  static constexpr int Audio = 0;
  static constexpr int LowVideo = 480;
  static constexpr int HighVideo = 720;

  int annSongId = -1;
  int annId = -1;
  int malId = 0;
  int aniListId = 0;
  int kitsuId = 0;
  QString animeEnglish;
  QString animeRomaji;
  QString name;
  QString artist;
  QString composer;
  QString arranger;
  int kind = 0;
  int number = 0;
  QString animeType;
  int year = 0;
  // 0 winter, 1 spring, 2 summer, 3 fall; -1 when unknown.
  int season = -1;
  double difficulty = -1;
  QMap<int, QString> files;

  // The "songInfo" of "answer results", or of a game joined midway.
  static SongInfo fromReveal(const QJsonObject &songInfo);
  static SongInfo fromJson(const QJsonObject &json);
  // The host's file names from a "videoMap" or "videoTargetMap", by resolution.
  static QMap<int, QString> filesOf(const QJsonObject &hosts);
  static QMap<int, QString> filesFromJson(const QJsonObject &json);
  static QJsonObject filesToJson(const QMap<int, QString> &files);
  // A file as a link anyone can open.
  static QString fileUrl(const QString &fileName);

  QString anime() const { return animeEnglish.isEmpty() ? animeRomaji : animeEnglish; }
  // "OP1", "ED2", "INS".
  QString kindCode() const;
  // What this app saves: the same fields as the export, without the links it can rebuild.
  QJsonObject toJson() const;
  // For other people and other tools: names, ids, list links and file links spelled out.
  QJsonObject toExportJson() const;
};
