import QtQuick
import QtQuick.Layouts
import Amq

// The settings of a room: what a host picks when opening one, and what they can change later in the lobby. Everything
// the server needs but the form doesn't show keeps AMQ's default. The advanced tab refines the basic one.
ColumnLayout {
  id: form

  // Turns the form into what will be sent, for the advanced tab to show what the basic tab stands for.
  required property var rooms

  // Opening a room also asks for its name, privacy and a solo option; the lobby keeps the name but not the rest.
  property bool editing: false

  readonly property var scoringNames: [qsTr("Count"), qsTr("Hint"), qsTr("Speed"), qsTr("Lives"), qsTr("Boss")]
  readonly property var scoreTypes: [1, 2, 3, 4, 5]
  readonly property var answerNames: [qsTr("Typing"), qsTr("Mix"), qsTr("Multiple choice")]
  readonly property var answerModes: [1, 2, 3]
  readonly property var selectionNames: [qsTr("Random"), qsTr("Mix"), qsTr("Watched")]
  readonly property var selections: [1, 2, 3]
  readonly property var levelIds: ["beginner", "easy", "medium", "hard", "expert"]
  readonly property var levelNames: [qsTr("Beginner"), qsTr("Easy"), qsTr("Medium"), qsTr("Hard"), qsTr("Expert")]

  property var levelsOn: ({})
  // The complete settings the form started from: it carries what it doesn't show back to the server.
  property var base: ({})

  function apply(values) {
    base = values.base
    nameField.text = values.roomName
    privateCheck.checked = values.isPrivate
    passwordField.text = values.password
    soloCheck.checked = values.solo
    players.value = values.roomSize
    songs.value = values.numberOfSongs
    teams.value = values.teamSize
    guess.value = values.guessSeconds
    openingsCheck.checked = values.openings
    endingsCheck.checked = values.endings
    insertsCheck.checked = values.inserts
    selectionTabs.currentIndex = Math.max(0, selections.indexOf(values.songSelection))
    const on = {}
    for (const level of values.difficulty)
      on[level] = true
    levelsOn = on
    scoringTabs.currentIndex = Math.max(0, scoreTypes.indexOf(values.scoreType))
    lives.value = values.lives
    answeringTabs.currentIndex = Math.max(0, answerModes.indexOf(values.answeringMode))
    skipGuessing.checked = values.skipGuessing
    skipReplay.checked = values.skipReplay
    queueing.checked = values.queueing
    duplicates.checked = values.duplicates
    rebroadcast.checked = values.rebroadcastSongs
    dubSongs.checked = values.dubSongs
    fullRange.checked = values.fullSongRange
    quizJoin.checked = values.quizJoin
    advanced.apply(values)
    showErrors({})
  }

  // A basic setting was edited: the advanced part it stands for follows it again.
  function basicEdited(part) {
    if (part === "selection")
      advanced.selectionAdvanced = false
    else if (part === "types")
      advanced.typesAdvanced = false
    else if (part === "difficulty")
      advanced.difficultyAdvanced = false
    else if (part === "guess")
      advanced.guessRandom = false
    advanced.follow(rooms.settled(collect()))
  }

  function collect() {
    return Object.assign(advanced.collect(), {
      base: base,
      roomName: nameField.text,
      isPrivate: privateCheck.checked,
      password: passwordField.text,
      solo: soloCheck.checked,
      roomSize: players.value,
      numberOfSongs: songs.value,
      teamSize: teams.value,
      guessSeconds: guess.value,
      openings: openingsCheck.checked,
      endings: endingsCheck.checked,
      inserts: insertsCheck.checked,
      songSelection: selections[selectionTabs.currentIndex],
      difficulty: levelIds.filter(id => levelsOn[id] === true),
      scoreType: scoreTypes[scoringTabs.currentIndex],
      lives: lives.value,
      answeringMode: answerModes[answeringTabs.currentIndex],
      skipGuessing: skipGuessing.checked,
      skipReplay: skipReplay.checked,
      queueing: queueing.checked,
      duplicates: duplicates.checked,
      rebroadcastSongs: rebroadcast.checked,
      dubSongs: dubSongs.checked,
      fullSongRange: fullRange.checked,
      quizJoin: quizJoin.checked
    })
  }

  function showErrors(errors) {
    nameField.error = errors.roomName || ""
    passwordField.error = errors.password || ""
    songTypesError.text = errors.songTypes || ""
    difficultyError.text = errors.difficulty || ""
    advanced.showErrors(errors)
    if (errors.selectionCounts || errors.typeCounts || errors.animeTypes)
      modeTabs.currentIndex = 1
    else if (Object.keys(errors).length > 0)
      modeTabs.currentIndex = 0
    if (errors.roomName)
      nameField.focusInput()
    else if (errors.password)
      passwordField.focusInput()
  }

  spacing: Theme.space4

  RuTabs {
    id: modeTabs
    model: [qsTr("Basic"), qsTr("Advanced")]
    Layout.fillWidth: true
  }

  ColumnLayout {
    id: basic
    visible: modeTabs.currentIndex === 0
    spacing: Theme.space3
    Layout.fillWidth: true

    RuText {
      text: qsTr("* required")
      kind: "meta"
      Layout.fillWidth: true
    }

    SettingsGroup {
      title: qsTr("Room")
      Layout.fillWidth: true

      RuField {
        id: nameField
        visible: form.editing || !soloCheck.checked
        label: qsTr("Room name")
        required: true
        placeholderText: qsTr("e.g. Night openings")
        maximumLength: 20
        Layout.fillWidth: true
        onTextChanged: error = ""
      }
      RuCheck {
        id: soloCheck
        visible: !form.editing
        text: qsTr("Solo room: just you")
        Layout.fillWidth: true
      }
      RuCheck {
        id: privateCheck
        visible: !form.editing && !soloCheck.checked
        text: qsTr("Private room")
        Layout.fillWidth: true
      }
      RuField {
        id: passwordField
        visible: !form.editing && !soloCheck.checked && privateCheck.checked
        label: qsTr("Password")
        required: true
        echoMode: TextInput.Password
        revealable: true
        Layout.fillWidth: true
        onTextChanged: error = ""
      }
      RuStepper {
        id: players
        visible: !soloCheck.checked
        label: qsTr("Players")
        from: 2
        to: 40
        Layout.fillWidth: true
      }
      RuStepper {
        id: teams
        visible: !soloCheck.checked
        label: qsTr("Team size (1 is solo play)")
        from: 1
        to: 8
        Layout.fillWidth: true
      }
    }

    SettingsGroup {
      title: qsTr("Songs")
      Layout.fillWidth: true

      RuStepper {
        id: songs
        label: qsTr("Number of songs")
        from: 5
        to: 100
        step: 5
        Layout.fillWidth: true
        onMoved: form.basicEdited("")
      }
      RuStepper {
        id: guess
        label: qsTr("Time to answer")
        from: 5
        to: 60
        suffix: qsTr(" s")
        Layout.fillWidth: true
        onMoved: form.basicEdited("guess")
      }
    }

    SettingsGroup {
      title: qsTr("Song types")
      Layout.fillWidth: true

      Flow {
        spacing: Theme.space4
        Layout.fillWidth: true

        RuCheck {
          id: openingsCheck
          onToggled: form.basicEdited("types")
          text: qsTr("Openings")
        }
        RuCheck {
          id: endingsCheck
          onToggled: form.basicEdited("types")
          text: qsTr("Endings")
        }
        RuCheck {
          id: insertsCheck
          onToggled: form.basicEdited("types")
          text: qsTr("Inserts")
        }
      }
      RuText {
        id: songTypesError
        visible: text.length > 0
        kind: "meta"
        color: Theme.danger
        font.weight: Font.ExtraBold
        Layout.fillWidth: true
      }
    }

    SettingsGroup {
      title: qsTr("Which songs")
      Layout.fillWidth: true

      RuTabs {
        id: selectionTabs
        model: form.selectionNames
        Layout.fillWidth: true
        onActivated: form.basicEdited("selection")
      }
    }

    SettingsGroup {
      title: qsTr("Difficulty")
      Layout.fillWidth: true

      Flow {
        spacing: Theme.space4
        Layout.fillWidth: true

        Repeater {
          model: form.levelIds

          delegate: RuCheck {
            required property int index
            required property string modelData

            text: form.levelNames[index]
            checked: form.levelsOn[modelData] === true
            onToggled: {
              const on = Object.assign({}, form.levelsOn)
              on[modelData] = checked
              form.levelsOn = on
              form.basicEdited("difficulty")
            }
          }
        }
      }
      RuText {
        id: difficultyError
        visible: text.length > 0
        kind: "meta"
        color: Theme.danger
        font.weight: Font.ExtraBold
        Layout.fillWidth: true
      }
    }

    SettingsGroup {
      title: qsTr("Scoring")
      Layout.fillWidth: true

      RuTabs {
        id: scoringTabs
        model: form.scoringNames
        Layout.fillWidth: true
      }
      RuStepper {
        id: lives
        visible: form.scoreTypes[scoringTabs.currentIndex] === 4
        label: qsTr("Lives")
        from: 1
        to: 5
        Layout.fillWidth: true
      }
    }

    SettingsGroup {
      title: qsTr("Answering")
      Layout.fillWidth: true

      RuTabs {
        id: answeringTabs
        model: form.answerNames
        Layout.fillWidth: true
      }
    }

    SettingsGroup {
      title: qsTr("Options")
      Layout.fillWidth: true

      RuCheck {
        id: skipGuessing
        text: qsTr("Skip guessing")
        Layout.fillWidth: true
      }
      RuCheck {
        id: skipReplay
        text: qsTr("Skip results")
        Layout.fillWidth: true
      }
      RuCheck {
        id: quizJoin
        text: qsTr("Late join")
        Layout.fillWidth: true
      }
      RuCheck {
        id: queueing
        text: qsTr("Queueing")
        Layout.fillWidth: true
      }
      RuCheck {
        id: duplicates
        text: qsTr("Duplicate shows")
        Layout.fillWidth: true
      }
      RuCheck {
        id: rebroadcast
        text: qsTr("Include rebroadcast songs")
        Layout.fillWidth: true
      }
      RuCheck {
        id: dubSongs
        text: qsTr("Include dub songs")
        Layout.fillWidth: true
      }
      RuCheck {
        id: fullRange
        text: qsTr("Full song range")
        Layout.fillWidth: true
      }
    }
  }

  AdvancedSettingsForm {
    id: advanced
    visible: modeTabs.currentIndex === 1
    songCount: songs.value
    Layout.fillWidth: true
  }
}
