# AMQ Client

A native client for [Anime Music Quiz](https://animemusicquiz.com), written in C++ with Qt 6 (QML). One code base
for Windows and Android, made first for phones.

> Beta. Versions are `0.X.Y`: `X` brings new features, `Y` bug fixes.

## Download

Get the latest build from [Releases](https://github.com/Mxyuki/AMQCPP/releases/latest):

- **Windows**: `AMQClient-<version>-windows-setup.exe`
- **Android**: `AMQClient-<version>-android.apk` (allow installs from unknown sources)

The app checks for a new release at launch, then downloads and opens the installer for you.

## Features

- Sign in; every account you choose to remember is saved encrypted on the device, one tap to switch or remove
- Live room browser: what each room plays, difficulty, teams, every setting
- Room lobby: players, ready and start, chat, teams with their own colors and chat
- Quiz: the song, downloaded ahead of its round (and the video at the reveal in 480p/720p), everyone's answers, anime name suggestions that forgive
  symbols, skip, pause, vote back to lobby, scores, automatic skip votes; in teams, a teammate's whole answer, and a
  tap on it answers the same
- Hosting with saved presets; the last settings played come back next time; solo rooms
- Custom quizzes: browse the official, public, favorite, your own and your friends' quizzes, then host one, solo or
  with others
- History of your last games, with every song and your answers
- Friend list on every page, invitations, profiles, direct messages with friends
- English, French and Japanese, following the system language or picked in the settings
- Settings: auto-skip, anime lists (MyAnimeList, AniList, Kitsu, AnimeOshi) and which watch statuses count
- Developer tab: send any known socket command and watch every event

## Layout

| Path | Purpose |
| --- | --- |
| `src/core/` | UI-free library: sign-in, Socket.IO client, command catalog, parsing of rooms, lobby, quiz, profiles and settings, game history, presets, release check. |
| `src/app/` | Qt Quick app: `AmqController` (bridge to QML) and one controller per feature, `main.cpp`. |
| `qml/` | User interface, shared by desktop and Android. |
| `assets/` | Socket command catalog, AMQ's English strings, fonts, app icon. |
| `Ruruka-UI/` | Design kit assets (icons, fonts, tokens). |
| `android/` | Android manifest, activity (system insets, keyboard, update install) and launcher icons. |
| `installer/` | Windows installer (Qt Installer Framework). |
| `i18n/` | Translations: one file per language with every string of the app (see `i18n/README.md`). |
| `tests/` | Core library tests. |

## Build

Qt 6.10 with `qtwebsockets`, `qtmultimedia`, `qtimageformats` and the Linguist tools (`lupdate`, `lrelease`), from the Qt online installer or
[aqtinstall](https://github.com/miurahr/aqtinstall). In the commands below, `<Qt>` is the Qt folder (for example
`C:/Qt`).

### Windows (MinGW)

```sh
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH=<Qt>/6.10.3/mingw_64
cmake --build build
./build/amqclient.exe
```

- `powershell -File tools/package.ps1 -QtRoot <Qt>`: Release build with the Qt runtime in `dist/AMQClient/`.
- `powershell -File tools/installer.ps1 -QtRoot <Qt>`: the installer in `release/` (needs the Qt Installer
  Framework).
- `./build/core_tests.exe`: core tests.

### Android

Needs Qt for Android (`android_arm64_v8a`), JDK 17 and the Android SDK with `platforms;android-35`,
`build-tools;35.0.0` and `ndk;27.2.12479018`.

```sh
<Qt>/6.10.3/android_arm64_v8a/bin/qt-cmake -S . -B build-android -G Ninja \
  -DQT_HOST_PATH=<Qt>/6.10.3/mingw_64 -DANDROID_SDK_ROOT=<sdk> -DANDROID_NDK_ROOT=<sdk>/ndk/27.2.12479018 \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-android --target apk
```

## Command line

- `--config account.json`: sign in with `{"username": "...", "password": "..."}` and print server events.
- `--quit-after <seconds>`, `--screenshot <file>`, `--size 390x844`: unattended runs and screenshots.
- `--replay events.json`: show the signed-in app from recorded server events, offline.

## Disclaimer

Unofficial and not affiliated with Anime Music Quiz.
