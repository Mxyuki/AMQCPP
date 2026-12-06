import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// Where you type your answer, with the last one sent just above it. As you type, matching anime names appear over
// that line (tap one to answer with it);
// symbols are forgiven, so "Spy Family" and "Spy x Family" both find "Spy × Family". The list scrolls, and long names
// wrap so the season at the end stays readable. You can send again until the time is up; the last one counts.
ColumnLayout {
  id: box

  required property AmqController amq

  // How tall the list may grow, in rows; past that it scrolls.
  property real visibleRows: 4.5
  property var suggestions: []
  property int highlighted: -1

  readonly property var quiz: amq.quiz
  // On the seat layout the sent line and the field keep their place while hidden, so nothing above them moves.
  property bool steadyLayout: false
  readonly property bool sentShown: quiz.canAnswer && quiz.myAnswer.length > 0
  readonly property real steadyHeight: sentRow.implicitHeight + spacing + fieldRow.implicitHeight
  readonly property bool showSuggestions: quiz.canAnswer && suggestions.length > 0 && field.inputItem.activeFocus

  function send() {
    if (highlighted >= 0 && highlighted < suggestions.length)
      choose(suggestions[highlighted])
    else
      quiz.submitAnswer(field.displayText)
  }

  function choose(name) {
    Qt.inputMethod.reset()
    field.text = name
    suggestions = []
    quiz.submitAnswer(name)
  }

  function updateSuggestions() {
    suggestions = quiz.suggest(field.displayText)
    highlighted = -1
    list.positionViewAtBeginning()
  }

  function moveHighlight(step) {
    highlighted = Math.max(-1, Math.min(suggestions.length - 1, highlighted + step))
    if (highlighted >= 0)
      list.positionViewAtIndex(highlighted, ListView.Contain)
  }

  property int round: quiz.songNumber

  onRoundChanged: {
    field.text = ""
    suggestions = []
  }

  spacing: Theme.space1

  RowLayout {
    id: sentRow
    visible: box.steadyLayout || box.sentShown
    opacity: box.sentShown ? 1 : 0
    spacing: Theme.space1
    Layout.fillWidth: true

    RuIcon {
      name: "check"
      size: 14
      color: Theme.success
    }
    RuText {
      text: qsTr("Sent: %1").arg(box.quiz.myAnswer)
      kind: "meta"
      color: Theme.success
      elide: Text.ElideRight
      maximumLineCount: 1
      Layout.fillWidth: true
    }
  }
  // The suggestions float over what is above the field, so opening them never moves it.
  Item {
    visible: box.steadyLayout || box.quiz.canAnswer
    opacity: box.quiz.canAnswer ? 1 : 0
    enabled: box.quiz.canAnswer
    implicitHeight: fieldRow.implicitHeight
    Layout.fillWidth: true

    RowLayout {
      id: fieldRow
      width: parent.width
      spacing: Theme.space2

      RuField {
        id: field
        label: qsTr("Your answer")
        labelVisible: false
        placeholderText: qsTr("Type the anime name")
        inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
        Layout.fillWidth: true
        onDisplayTextChanged: box.updateSuggestions()
        onAccepted: box.send()

        Keys.onDownPressed: box.moveHighlight(1)
        Keys.onUpPressed: box.moveHighlight(-1)
      }
      RuButton {
        text: qsTr("Answer")
        variant: "primary"
        iconName: "check"
        enabled: field.displayText.trim().length > 0
        onClicked: box.send()
      }
    }
    RuSurface {
      visible: box.showSuggestions
      z: 1
      width: parent.width - Theme.shadowSmall
      y: -height - Theme.space1
      implicitHeight: Math.min(list.contentHeight, box.visibleRows * Theme.hitTarget) + 2 * Theme.space1
      radius: Theme.radiusSmall
      outlineWidth: Theme.outlineThin
      shadowSize: Theme.shadowSmall

      ListView {
        id: list
        x: Theme.space1
        y: Theme.space1
        width: parent.width - 2 * Theme.space1
        height: parent.height - 2 * Theme.space1
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        model: box.suggestions
        ScrollBar.vertical: ScrollBar {}

        delegate: Rectangle {
          id: row

          required property int index
          required property string modelData

          width: list.width
          height: Math.max(Theme.hitTarget, name.implicitHeight + 2 * Theme.space2)
          radius: Theme.radiusSmall - 2
          color: box.highlighted === index || area.containsMouse ? Theme.blond : "transparent"

          RuText {
            id: name
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: Theme.space3
            anchors.rightMargin: Theme.space3
            text: row.modelData
            kind: "label"
            font.pixelSize: Theme.sizeMd
            lineHeight: 1.1
          }
          MouseArea {
            id: area
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: box.choose(row.modelData)
          }
        }
      }
    }
  }

  RowLayout {
    visible: box.quiz.canJoinGame || box.quiz.joiningGame
    spacing: Theme.space2
    Layout.fillWidth: true

    RuText {
      text: box.quiz.joiningGame ? qsTr("Joining the game…") : qsTr("Late join open.")
      kind: "note"
      Layout.fillWidth: true
    }
    RuButton {
      text: qsTr("Join the game")
      variant: "primary"
      iconName: "play"
      busy: box.quiz.joiningGame
      enabled: box.quiz.canJoinGame
      onClicked: box.quiz.joinGame()
    }
  }
  RuText {
    visible: box.quiz.isSpectator && !box.quiz.canJoinGame && !box.quiz.joiningGame && box.quiz.phase !== "over"
    text: qsTr("Watching.")
    kind: "note"
    Layout.fillWidth: true
  }
}
