#pragma once

#include <QString>
#include <QVariantList>

#include "Room.h"

// A room's settings in words, for the room details window and the room cards.
namespace RoomSettingsView {

// Sections of label/value rows: [{title, rows: [{label, value}]}].
QVariantList sections(const Room &room);

QString difficultyText(const Room::Difficulty &difficulty);
QString songKindsText(const Room::SongKinds &kinds);

}  // namespace RoomSettingsView
