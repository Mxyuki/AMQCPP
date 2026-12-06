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
- Ranked and themed quizzes from the home page: today's state, the countdown to the next region, each region's
  start in your own time, Novice or Expert, and the weekly schedule (ranked, themed quizzes, championship, rest
  day); themed teams made or joined with a code in the lobby; in the game, your group with one tap to group 1, and
  the scores with a Friends tab showing their last answer, right or wrong
- Hosting with saved presets; the last settings played come back next time; solo rooms; an Advanced tab like AMQ's
  (exact song and type counts, difficulty and popularity in %, random guess time and sample point, several year
  periods, scores, anime types); AMQ's settings codes, copied or pasted to bring settings over from AMQ's own site;
  a room switches between a standard and a community quiz
- Custom quizzes: browse the official, public, favorite, your own and your friends' quizzes, then host one, solo or
  with others
- History of your last games, with every song and your answers; export a game or all of them as JSON (song ids,
  mp3/480p/720p links) for other tools
- Your record on every song: plays and correct guesses alone, games with others shown apart, and your last 5 answers
  given alone, also shown at the reveal
- Song library: every song AMQ can play, searched by anime, title, artist, composer or arranger, filtered by type,
  your record, your anime list, your guess rate or how many people sing; listen, watch with a timeline and volume, copy the links, and
  export the list as JSON
- Training: flash-card decks of songs (a library search, a game of your history, an AnisongDB or exported JSON file)
  with spaced repetition and a daily goal set for you; new songs are shuffled so one anime's songs never play in a
  row; each run plays the songs due as your own private custom quiz, so it still earns EXP, and
  the quiz is rewritten after every game; all decks share that one quiz, so training takes a single quiz slot
- Home page with your level and EXP bar, tickets, notes and rhythm, and AMQ's own art on every way in
- Quiz on a big screen: everyone seated as a full AMQ avatar on its background, posing for the round (thinking,
  answered, right, wrong), with level, score, answer and lives; 8 per page, whole teams kept together; the time bar
  sits under the answer field with the seconds left; hint rooms get their hint buttons and multiple choice its
  answer grid; avatar animations can be turned off in the settings
- Avatars: every skin in one grid (yours, favorites, all, missing), searched and filtered by ticket tier; wear a
  skin, add it to favorites, set it as the resonance target; ticket rolls of 1 or 10, aimed with tokens, played as
  a full gacha reveal; the resonance counter shows the rolls and levels still needed, with and without tokens
- Profiles with their badges laid out as on AMQ and a link to the player's anime list
- Friend list on every page, invitations, profiles, direct messages with friends
- English, French and Japanese, following the system language or picked in the settings
- Settings: auto-skip, anime lists (MyAnimeList, AniList, Kitsu, AnimeOshi) and which watch statuses count, and the
  song server (eudist, naedist, nawdist), picked by a speed test on the first run
- Developer tab: send any known socket command and watch every event

## Layout

| Path | Purpose |
| --- | --- |
| `src/core/` | UI-free library: sign-in, Socket.IO client, command catalog, parsing of rooms, lobby, quiz (hints, poses, seat pages), profiles and settings, the avatar shop and the player's progress, the ranked state and schedule, game history, song records and the song library, song imports, training decks, presets, AMQ settings codes, release check. |
| `src/app/` | Qt Quick app: `AmqController` (bridge to QML) and one controller per feature, `main.cpp`. |
| `qml/` | User interface, shared by desktop and Android. |
| `assets/` | Socket command catalog, AMQ's English strings, AMQ's settings code schemas, fonts, app icon. |
| `Ruruka-UI/` | Design kit assets (icons, fonts, tokens). |
| `android/` | Android manifest, activity (system insets, keyboard, update install) and launcher icons. |
| `installer/` | Windows installer (Qt Installer Framework). |
| `i18n/` | Translations: one file per language with every string of the app (see `i18n/README.md`). |
| `tests/` | Core library tests. |

## Build

Qt 6.10 with `qtwebsockets`, `qtmultimedia` (Qt Concurrent ships with the base), `qtimageformats` and the Linguist tools (`lupdate`, `lrelease`), from the Qt online installer or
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
