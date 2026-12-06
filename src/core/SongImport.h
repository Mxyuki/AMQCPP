#pragma once

#include <QByteArray>
#include <QList>

#include "SongInfo.h"

// Songs read from a file someone shares: an AnisongDB search result, this app's game or library export, or a plain
// list of AMQ song ids. Only songs with an AMQ song id are kept; the rest is filled from the library when it knows
// them.
namespace SongImport {

// Empty when the file is none of the known formats or holds no song.
QList<SongInfo> parse(const QByteArray &json);

}  // namespace SongImport
