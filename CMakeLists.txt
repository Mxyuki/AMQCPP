cmake_minimum_required(VERSION 3.21)
project(AmqClient VERSION 0.8.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.10 REQUIRED COMPONENTS
  Core Concurrent Network WebSockets Multimedia Gui Qml Quick QuickControls2 Svg LinguistTools)
# Translated languages besides English; see i18n/README.md to add one.
qt_standard_project_setup(REQUIRES 6.5 I18N_SOURCE_LANGUAGE en I18N_TRANSLATED_LANGUAGES fr ja)

add_library(amqcore STATIC
  src/core/AccountVault.cpp
  src/core/AccountVault.h
  src/core/Aes256.cpp
  src/core/Aes256.h
  src/core/AppRelease.cpp
  src/core/AppRelease.h
  src/core/SecretBox.cpp
  src/core/SecretBox.h
  src/core/SettingCode.cpp
  src/core/SettingCode.h
  src/core/ServerText.cpp
  src/core/ServerText.h
  src/core/AnswerSuggestions.cpp
  src/core/AnswerSuggestions.h
  src/core/Avatar.cpp
  src/core/Avatar.h
  src/core/CommandCatalog.cpp
  src/core/CommandCatalog.h
  src/core/CustomQuiz.cpp
  src/core/CustomQuiz.h
  src/core/Friend.cpp
  src/core/GameHistory.cpp
  src/core/GameHistory.h
  src/core/HostPresets.cpp
  src/core/HostPresets.h
  src/core/HostSettings.cpp
  src/core/HostSettings.h
  src/core/Friend.h
  src/core/Lobby.cpp
  src/core/Lobby.h
  src/core/PlayerProfile.cpp
  src/core/PlayerProfile.h
  src/core/Quiz.cpp
  src/core/Quiz.h
  src/core/QuizSchedule.cpp
  src/core/QuizSchedule.h
  src/core/Ranked.cpp
  src/core/Ranked.h
  src/core/Room.cpp
  src/core/SongInfo.cpp
  src/core/SongInfo.h
  src/core/SongImport.cpp
  src/core/SongImport.h
  src/core/SongLibrary.cpp
  src/core/SongLibrary.h
  src/core/SongRecords.cpp
  src/core/SongRecords.h
  src/core/AvatarCatalog.cpp
  src/core/AvatarCatalog.h
  src/core/CdnImage.cpp
  src/core/CdnImage.h
  src/core/PlayerProgress.cpp
  src/core/PlayerProgress.h
  src/core/QuizRules.cpp
  src/core/QuizRules.h
  src/core/SeatPages.cpp
  src/core/SeatPages.h
  src/core/TeamPalette.cpp
  src/core/TeamPalette.h
  src/core/TrainingDeck.cpp
  src/core/TrainingDeck.h
  src/core/UserSettings.cpp
  src/core/UserSettings.h
  src/core/Room.h
  src/core/AmqSession.cpp
  src/core/AmqSession.h
  src/core/SocketIoClient.cpp
  src/core/SocketIoClient.h
)
target_include_directories(amqcore PUBLIC src/core)
target_link_libraries(amqcore PUBLIC Qt6::Core Qt6::Network Qt6::WebSockets)
# AMQ's room settings code schemas, extracted from amq-client's settingSerilizer.js.
qt_add_resources(amqcore setting_codes PREFIX /amqcore BASE assets FILES assets/setting-codes.json)

qt_add_executable(amqclient
  src/app/main.cpp
  src/app/AccountsModel.cpp
  src/app/AccountsModel.h
  src/app/AmqController.cpp
  src/app/AmqController.h
  src/app/AppLanguage.cpp
  src/app/AppLanguage.h
  src/app/AppSettings.cpp
  src/app/AppSettings.h
  src/app/AvatarController.cpp
  src/app/AvatarController.h
  src/app/AvatarSkinModel.cpp
  src/app/AvatarSkinModel.h
  src/app/CdnImages.cpp
  src/app/CdnImages.h
  src/app/CachedNetworkAccessManager.cpp
  src/app/CachedNetworkAccessManager.h
  src/app/DisplaySettings.cpp
  src/app/DisplaySettings.h
  src/app/EventLogModel.cpp
  src/app/EventLogModel.h
  src/app/ChatModel.cpp
  src/app/ChatModel.h
  src/app/CustomQuizController.cpp
  src/app/CustomQuizController.h
  src/app/CustomQuizListModel.cpp
  src/app/CustomQuizListModel.h
  src/app/FriendFilterModel.cpp
  src/app/FriendFilterModel.h
  src/app/FriendListModel.cpp
  src/app/FriendListModel.h
  src/app/FriendsController.cpp
  src/app/FriendsController.h
  src/app/HistoryController.cpp
  src/app/HistoryController.h
  src/app/HostPresetsController.cpp
  src/app/HostPresetsController.h
  src/app/IconPaths.cpp
  src/app/IconPaths.h
  src/app/LibraryController.cpp
  src/app/LibraryController.h
  src/app/LibrarySongModel.cpp
  src/app/LibrarySongModel.h
  src/app/LobbyController.cpp
  src/app/LobbyController.h
  src/app/MessagesController.cpp
  src/app/MessagesController.h
  src/app/ParticipantModel.cpp
  src/app/ParticipantModel.h
  src/app/ProfileController.cpp
  src/app/ProfileController.h
  src/app/QuizController.cpp
  src/app/QuizController.h
  src/app/QuizPlayback.cpp
  src/app/QuizPlayback.h
  src/app/QuizPlayerModel.cpp
  src/app/QuizPlayerModel.h
  src/app/QuizPlayerFilter.cpp
  src/app/QuizPlayerFilter.h
  src/app/RankedController.cpp
  src/app/RankedController.h
  src/app/RoomBrowser.cpp
  src/app/RoomBrowser.h
  src/app/RoomFilterModel.cpp
  src/app/RoomFilterModel.h
  src/app/RoomListModel.cpp
  src/app/RoomSettingsView.cpp
  src/app/RoomSettingsView.h
  src/app/RoomListModel.h
  src/app/ServerStrings.cpp
  src/app/ServerStrings.h
  src/app/SongPreview.cpp
  src/app/SongPreview.h
  src/app/SystemInsets.cpp
  src/app/SystemInsets.h
  src/app/TrainingController.cpp
  src/app/TrainingController.h
  src/app/MediaServers.cpp
  src/app/MediaServers.h
  src/app/UpdateChecker.cpp
  src/app/UpdateChecker.h
  src/app/UserSettingsController.cpp
  src/app/UserSettingsController.h
)

# The exe's own icon in Explorer and the taskbar; the window icon comes from assets/app/icon.png at run time.
if(WIN32)
  target_sources(amqclient PRIVATE assets/app/icon.rc)
endif()

set_source_files_properties(qml/theme/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

# Design assets come straight from the Ruruka-UI kit (icons, kira, stickers); fonts are its woff2 converted to ttf.
# commands.json is the catalog of socket commands, generated from the AMQ client source; server-strings.json is AMQ's
# English text (amq-client/locales/en.json), used to read the alerts the server sends as keys.
set(RURUKA_ICONS ${CMAKE_SOURCE_DIR}/Ruruka-UI/assets/icons/icons.json)
file(GLOB FONT_FILES ${CMAKE_SOURCE_DIR}/assets/fonts/*.ttf)
set(DESIGN_ASSETS ${RURUKA_ICONS} ${FONT_FILES}
  ${CMAKE_SOURCE_DIR}/assets/commands.json
  ${CMAKE_SOURCE_DIR}/assets/server-strings.json
  ${CMAKE_SOURCE_DIR}/assets/app/icon.png
  ${CMAKE_SOURCE_DIR}/assets/app/logo.png
  ${CMAKE_SOURCE_DIR}/assets/notify.wav
  ${CMAKE_SOURCE_DIR}/Ruruka-UI/assets/kira.svg
  ${CMAKE_SOURCE_DIR}/Ruruka-UI/assets/stickers/loupe.png)
foreach(asset IN LISTS DESIGN_ASSETS)
  cmake_path(RELATIVE_PATH asset BASE_DIRECTORY ${CMAKE_SOURCE_DIR} OUTPUT_VARIABLE relative)
  string(REPLACE "Ruruka-UI/" "" alias ${relative})
  set_source_files_properties(${asset} PROPERTIES QT_RESOURCE_ALIAS ${alias})
endforeach()

qt_add_qml_module(amqclient
  URI Amq
  VERSION 1.0
  QML_FILES
    qml/Main.qml
    qml/UpdateDialog.qml
    qml/theme/Theme.qml
    qml/components/AppLogo.qml
    qml/components/ExportButton.qml
    qml/components/RuAvatar.qml
    qml/components/RuButton.qml
    qml/components/RuCheck.qml
    qml/components/RuChip.qml
    qml/components/RuConfirm.qml
    qml/components/RuDialog.qml
    qml/components/RuDotGrid.qml
    qml/components/RuField.qml
    qml/components/RuFlickable.qml
    qml/components/RuIcon.qml
    qml/components/RuKira.qml
    qml/components/RuNotebookPage.qml
    qml/components/RuNotice.qml
    qml/components/RuPageHeader.qml
    qml/components/RuSurface.qml
    qml/components/RuPicture.qml
    qml/components/XpBar.qml
    qml/components/AvatarFigure.qml
    qml/components/CurrencyChip.qml
    qml/components/RuPopup.qml
    qml/components/RuPopupBody.qml
    qml/components/RuProgress.qml
    qml/components/RuSelect.qml
    qml/components/RuSlider.qml
    qml/components/RuStepper.qml
    qml/components/RuSpineTab.qml
    qml/components/RuTabs.qml
    qml/components/RuTape.qml
    qml/components/RuText.qml
    qml/components/RuTitleBar.qml
    qml/components/RuWindowButton.qml
    qml/components/RuWindowEdges.qml
    qml/pages/AppShell.qml
    qml/pages/RoomPage.qml
    qml/pages/Developer/CommandFieldInput.qml
    qml/pages/Developer/CommandForm.qml
    qml/pages/Developer/CommandSender.qml
    qml/pages/Developer/DeveloperPage.qml
    qml/pages/Developer/EventLog.qml
    qml/pages/Friends/ConversationView.qml
    qml/pages/Friends/FriendRow.qml
    qml/pages/Friends/FriendsPanel.qml
    qml/pages/Friends/InviteStack.qml
    qml/pages/Friends/MessageBubble.qml
    qml/pages/Friends/ProfileBadges.qml
    qml/pages/Friends/ProfileDialog.qml
    qml/pages/Friends/ProfileStat.qml
    qml/pages/History/HistoryGameCard.qml
    qml/pages/History/HistoryPage.qml
    qml/pages/History/HistorySongRow.qml
    qml/pages/Host/CustomQuizDialog.qml
    qml/pages/Host/CustomQuizHostForm.qml
    qml/pages/Host/CustomQuizRow.qml
    qml/pages/Host/AdvancedSettingsForm.qml
    qml/pages/Host/PresetsPopup.qml
    qml/pages/Host/RoomSettingsDialog.qml
    qml/pages/Host/RoomSettingsForm.qml
    qml/pages/Host/SettingsGroup.qml
    qml/pages/Lobby/ChatButton.qml
    qml/pages/Lobby/ChatPing.qml
    qml/pages/Lobby/ChatSheet.qml
    qml/pages/Lobby/ChatView.qml
    qml/pages/Lobby/DailyCountdown.qml
    qml/pages/Lobby/LobbyActions.qml
    qml/pages/Lobby/LobbyPage.qml
    qml/pages/Lobby/PlayerActions.qml
    qml/pages/Lobby/PlayerTile.qml
    qml/pages/Lobby/SpectatorList.qml
    qml/pages/Lobby/TeamPicker.qml
    qml/pages/Lobby/ThemedTeamMember.qml
    qml/pages/Lobby/ThemedTeamPanel.qml
    qml/pages/Avatars/AvatarCollection.qml
    qml/pages/Avatars/AvatarsPage.qml
    qml/pages/Avatars/GachaPanel.qml
    qml/pages/Avatars/ResonanceCard.qml
    qml/pages/Avatars/ResonanceFigure.qml
    qml/pages/Avatars/RewardCard.qml
    qml/pages/Avatars/RollButton.qml
    qml/pages/Avatars/RollShow.qml
    qml/pages/Avatars/SkinDialog.qml
    qml/pages/Avatars/SkinTile.qml
    qml/pages/Home/HomePage.qml
    qml/pages/Home/HomePlayCard.qml
    qml/pages/Home/HomeProfile.qml
    qml/pages/Home/HomeTile.qml
    qml/pages/Home/RankedCard.qml
    qml/pages/Home/RankedDayRow.qml
    qml/pages/Home/RankedScheduleDialog.qml
    qml/pages/Home/RankedSeriesChip.qml
    qml/pages/Library/LibraryFilters.qml
    qml/pages/Library/LibraryPage.qml
    qml/pages/Library/LibrarySongRow.qml
    qml/pages/Library/SongAnswers.qml
    qml/pages/Library/SongDialog.qml
    qml/pages/Library/SongPlayer.qml
    qml/pages/Library/SongTally.qml
    qml/pages/Training/AddSongsButton.qml
    qml/pages/Training/AddToDeckButton.qml
    qml/pages/Training/DeckCard.qml
    qml/pages/Training/DeckDialog.qml
    qml/pages/Training/DeckNameDialog.qml
    qml/pages/Training/LibraryPickerDialog.qml
    qml/pages/Training/TrainingPage.qml
    qml/pages/Quiz/AnswerBox.qml
    qml/pages/Quiz/GroupBar.qml
    qml/pages/Quiz/PlaybackPopup.qml
    qml/pages/Quiz/QuizActions.qml
    qml/pages/Quiz/PlayerAnswerCard.qml
    qml/pages/Quiz/QuizHeader.qml
    qml/pages/Quiz/QuizPage.qml
    qml/pages/Quiz/AvatarSeat.qml
    qml/pages/Quiz/SeatStage.qml
    qml/pages/Quiz/HintBar.qml
    qml/pages/Quiz/HintMarks.qml
    qml/pages/Quiz/ChoiceGrid.qml
    qml/pages/Quiz/QuizTimeBar.qml
    qml/pages/Quiz/QuizStage.qml
    qml/pages/Quiz/QuizThemedTeam.qml
    qml/pages/Quiz/ReturnVoteDialog.qml
    qml/pages/Quiz/RevealRecord.qml
    qml/pages/Quiz/ScoreRow.qml
    qml/pages/Quiz/ScoreboardPopup.qml
    qml/pages/Rooms/RoomCard.qml
    qml/pages/Rooms/RoomDetailsDialog.qml
    qml/pages/Rooms/RoomFilters.qml
    qml/pages/Rooms/RoomPasswordDialog.qml
    qml/pages/Rooms/RoomsPage.qml
    qml/pages/Settings/AccountSettings.qml
    qml/pages/Settings/AnimeListSettings.qml
    qml/pages/Settings/GameSettings.qml
    qml/pages/Settings/LanguageSettings.qml
    qml/pages/Settings/MediaServerSettings.qml
    qml/pages/Settings/SettingsPage.qml
    qml/pages/SignIn/AccountCard.qml
    qml/pages/SignIn/AccountPickerView.qml
    qml/pages/SignIn/CredentialsView.qml
    qml/pages/SignIn/SignInBrand.qml
    qml/pages/SignIn/SignInPage.qml
    qml/pages/SignIn/SignInPanel.qml
    qml/pages/SignIn/SignInStatus.qml
    qml/pages/SignIn/UnlockView.qml
  RESOURCES ${DESIGN_ASSETS}
)
target_include_directories(amqclient PRIVATE src/app)
target_compile_definitions(amqclient PRIVATE AMQ_VERSION="${PROJECT_VERSION}")
target_link_libraries(amqclient PRIVATE amqcore Qt6::Concurrent Qt6::Multimedia Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Svg)
set_target_properties(amqclient PROPERTIES WIN32_EXECUTABLE $<NOT:$<CONFIG:Debug>>)

# Every string the user reads goes through qsTr() or tr(); lupdate gathers them into one i18n/amqclient_<lang>.ts per
# language, compiled into the app under :/i18n. English only needs its plural forms ("1 song", "2 songs").
qt_add_translations(amqclient TS_FILE_BASE amqclient TS_FILE_DIR i18n LUPDATE_OPTIONS -no-obsolete)

if(ANDROID)
  # Each release needs a higher version code than the last: 0.2.1 becomes 201.
  math(EXPR ANDROID_VERSION_CODE
       "${PROJECT_VERSION_MAJOR} * 10000 + ${PROJECT_VERSION_MINOR} * 100 + ${PROJECT_VERSION_PATCH}")
  set_target_properties(amqclient PROPERTIES
    QT_ANDROID_PACKAGE_SOURCE_DIR ${CMAKE_SOURCE_DIR}/android
    QT_ANDROID_PACKAGE_NAME io.github.mxyuki.amqclient
    QT_ANDROID_TARGET_SDK_VERSION 35
    QT_ANDROID_VERSION_NAME ${PROJECT_VERSION}
    QT_ANDROID_VERSION_CODE ${ANDROID_VERSION_CODE})

  # Android has no OpenSSL that Qt can use: without these libraries every HTTPS request fails ("TLS initialization
  # failed"). Set FETCHCONTENT_SOURCE_DIR_ANDROID_OPENSSL to a local clone to skip the download.
  include(FetchContent)
  FetchContent_Declare(android_openssl
    URL https://github.com/KDAB/android_openssl/archive/b71f1470962019bd89534a2919f5925f93bc5779.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
  FetchContent_MakeAvailable(android_openssl)
  include(${android_openssl_SOURCE_DIR}/android_openssl.cmake)
  add_android_openssl_libraries(amqclient)
else()
  enable_testing()
  add_subdirectory(tests)
endif()
