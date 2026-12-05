import QtQuick
import QtQuick.Layouts
import Amq

// How to play the chosen custom quiz: alone or in a room others can join, and the rules AMQ lets it pick.
ColumnLayout {
  id: form

  property var quiz: ({})

  readonly property var playerNames: [qsTr("Solo"), qsTr("With others")]
  readonly property var scoringNames: [qsTr("Count"), qsTr("Hint"), qsTr("Speed")]
  readonly property var answerNames: [qsTr("Typing"), qsTr("Mix"), qsTr("Multiple choice")]
  readonly property bool solo: playersTabs.currentIndex === 0

  function reset() {
    playersTabs.currentIndex = 0
    scoringTabs.currentIndex = 0
    answeringTabs.currentIndex = 0
    nameField.text = ""
    passwordField.text = ""
    showErrors({})
  }

  // AMQ numbers its rule choices from 1, in the order of the tabs.
  function collect() {
    return {
      quizId: quiz.quizId,
      solo: solo,
      scoreType: scoringTabs.currentIndex + 1,
      answerType: answeringTabs.currentIndex + 1,
      roomName: nameField.text,
      password: passwordField.text
    }
  }

  function showErrors(errors) {
    nameField.error = errors.roomName || ""
  }

  spacing: Theme.space3

  ColumnLayout {
    spacing: Theme.space1
    Layout.fillWidth: true

    RuText {
      text: form.quiz.name || ""
      kind: "heading"
      Layout.fillWidth: true
    }
    RuText {
      text: qsTr("By %1 · %n song(s)", "", form.quiz.songCount || 0).arg(form.quiz.creator || "")
      kind: "meta"
      Layout.fillWidth: true
    }
    RuText {
      visible: text.length > 0
      text: form.quiz.description || ""
      kind: "body"
      font.pixelSize: Theme.sizeSm
      color: Theme.textSoft
      maximumLineCount: 4
      elide: Text.ElideRight
      Layout.fillWidth: true
    }
  }

  RuText {
    text: qsTr("Players")
    kind: "field"
    Layout.fillWidth: true
  }
  RuTabs {
    id: playersTabs
    model: form.playerNames
    Layout.fillWidth: true
  }
  RuField {
    id: nameField
    visible: !form.solo
    label: qsTr("Room name")
    required: true
    maximumLength: 20
    Layout.fillWidth: true
    onTextChanged: error = ""
  }
  RuField {
    id: passwordField
    visible: !form.solo
    label: qsTr("Password")
    hint: qsTr("Optional.")
    echoMode: TextInput.Password
    revealable: true
    Layout.fillWidth: true
  }

  RuText {
    text: qsTr("Scoring")
    kind: "field"
    Layout.fillWidth: true
  }
  RuTabs {
    id: scoringTabs
    model: form.scoringNames
    Layout.fillWidth: true
  }
  RuText {
    text: qsTr("Answering")
    kind: "field"
    Layout.fillWidth: true
  }
  RuTabs {
    id: answeringTabs
    model: form.answerNames
    Layout.fillWidth: true
  }
}
