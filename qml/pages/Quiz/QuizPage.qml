import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// The quiz itself. Everyone's answer is on screen at once, as cards with their avatar, so the round can be read at a
// glance; the scores drop down from the header. On a phone the chat hides until asked for.
Item {
  id: page

  required property AmqController amq

  readonly property var quiz: amq.quiz
  readonly property bool compact: width < Theme.compactWidth
  readonly property int gutter: compact ? Theme.space3 : Theme.space5
  readonly property int cardWidth: compact ? 168 : 230
  readonly property int columns: Math.max(1, Math.floor((grid.width + Theme.space2) / (cardWidth + Theme.space2)))
  readonly property int chatWidth: 320
  readonly property bool chatShown: !compact || chatSheet.open
  // A big window seats the players as full avatars, as AMQ does; a smaller one lists them as cards.
  readonly property real centerWidth: width - 2 * gutter - (compact ? 0 : chatWidth + Theme.space4)
  readonly property bool fullAvatars: !compact && centerWidth >= 620 && height >= 720
  // On the seat layout the top band and the controls keep their height whatever the phase, so the seats never move
  // when the video comes and goes or the answer field hides at the reveal.
  readonly property real topBand: Math.round(Math.max(150, Math.min(270, height * 0.24)))
  readonly property real controlsReserve: {
    let height = answerBox.steadyHeight + timeBar.implicitHeight + actions.implicitHeight + 2 * Theme.space3
    if (page.quiz.hints.length > 0)
      height += hintBar.implicitHeight + Theme.space3
    if (choiceGrid.visible)
      height += choiceGrid.implicitHeight + Theme.space3
    return height
  }

  RowLayout {
    anchors.fill: parent
    anchors.margins: page.gutter
    spacing: Theme.space4

    ColumnLayout {
      id: column
      spacing: Theme.space3
      Layout.fillWidth: true
      Layout.fillHeight: true

      QuizHeader {
        amq: page.amq
        compact: page.compact
        Layout.fillWidth: true
        onLeaveRequested: page.amq.lobby.leave()
      }
      QuizStage {
        id: quizStage
        amq: page.amq
        sideBySide: page.fullAvatars
        maxVideoHeight: page.compact ? page.height * 0.34 : (page.fullAvatars ? page.topBand : page.height * 0.5)
        Layout.fillWidth: true
        Layout.minimumHeight: page.fullAvatars ? page.topBand : -1
      }

      QuizThemedTeam {
        visible: page.quiz.themed && !page.quiz.isSpectator
        amq: page.amq
        Layout.fillWidth: true
      }
      GroupBar {
        visible: page.quiz.groupCount > 1
        amq: page.amq
        Layout.fillWidth: true
      }

      SeatStage {
        visible: page.fullAvatars
        quiz: page.quiz
        Layout.fillWidth: true
        Layout.fillHeight: true
      }

      Item {
        visible: !page.fullAvatars
        Layout.fillWidth: true
        Layout.fillHeight: true

        RuFlickable {
          anchors.fill: parent
          contentWidth: width
          contentHeight: grid.implicitHeight + Theme.space3
          ScrollBar.vertical: ScrollBar {}

          GridLayout {
            id: grid
            width: parent.width - Theme.space3
            columns: page.columns
            columnSpacing: Theme.space2
            rowSpacing: Theme.space2
            uniformCellWidths: true

            Repeater {
              model: page.quiz.stage

              delegate: PlayerAnswerCard {
                fullAnswer: inTeam && team === page.quiz.selfTeam && !isSelf
                pickable: fullAnswer && answerShown && answer.length > 0 && page.quiz.canAnswer
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                onPicked: answerBox.choose(answer)
              }
            }
          }
        }
      }

      // The controls stand at the bottom of their zone; on the seat layout the zone keeps its height.
      Item {
        z: 1
        Layout.fillWidth: true
        implicitHeight: page.fullAvatars ? Math.max(page.controlsReserve, controls.implicitHeight)
                                         : controls.implicitHeight

        ColumnLayout {
          id: controls
          anchors.left: parent.left
          anchors.right: parent.right
          anchors.bottom: parent.bottom
          spacing: Theme.space3

          HintBar {
            id: hintBar
            visible: page.quiz.hintsShown
            quiz: page.quiz
            Layout.fillWidth: true
          }
          ChoiceGrid {
            id: choiceGrid
            visible: page.quiz.choices.length > 0 && !page.quiz.isSpectator
            quiz: page.quiz
            Layout.fillWidth: true
          }
          AnswerBox {
            id: answerBox
            visible: page.quiz.choices.length === 0
            steadyLayout: page.fullAvatars
            amq: page.amq
            Layout.fillWidth: true
            Layout.fillHeight: false
          }
          QuizTimeBar {
            id: timeBar
            visible: page.fullAvatars || page.amq.quiz.guessSeconds > 0
            opacity: page.amq.quiz.guessSeconds > 0 ? 1 : 0
            quiz: page.amq.quiz
            Layout.fillWidth: true
          }
          QuizActions {
            id: actions
            amq: page.amq
            compact: page.compact
            showChatButton: page.compact
            Layout.fillWidth: true
            onChatRequested: chatSheet.open = true
          }
        }
      }
    }

    RuSurface {
      visible: !page.compact
      Layout.preferredWidth: page.chatWidth
      Layout.fillHeight: true
      Layout.rightMargin: Theme.shadow
      Layout.bottomMargin: Theme.shadow

      ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.space3
        spacing: Theme.space2

        RuText {
          text: qsTr("Chat")
          kind: "title"
          Layout.fillWidth: true
        }
        ChatView {
          amq: page.amq
          Layout.fillWidth: true
          Layout.fillHeight: true
        }
      }
    }
  }

  ReturnVoteDialog {
    amq: page.amq
  }

  ChatSheet {
    id: chatSheet
    amq: page.amq
    anchors.fill: parent
  }
}
