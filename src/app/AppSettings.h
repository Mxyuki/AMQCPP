#pragma once

#include <QSettings>

#include <memory>

// The app's own preferences (sound, presets...), in a file next to the saved accounts. Qt's default store needs an
// organization name, which this app doesn't set because it would move the saved accounts.
std::unique_ptr<QSettings> appSettings();
