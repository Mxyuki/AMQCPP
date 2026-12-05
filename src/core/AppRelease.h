#pragma once

#include <QByteArray>
#include <QString>
#include <QUrl>

#include <optional>

// A published version of this app, read from the repository's latest GitHub release.
struct AppRelease {
  enum class Platform { Windows, Android };

  QString version;
  QUrl notesUrl;
  QUrl downloadUrl;

  // The release's tag is its version ("v0.2.1"); the download is the asset made for the given platform, or the
  // release page when there is none.
  static std::optional<AppRelease> fromGitHub(const QByteArray &json, Platform platform);
  // Compares dotted versions number by number, so "0.10.0" is newer than "0.9.3".
  static bool isNewer(const QString &candidate, const QString &current);
};
