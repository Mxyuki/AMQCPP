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

  RowLayout {
    anchors.fill: parent
    anchors.margins: page.gutter
    spacing: Theme.space4

    ColumnLayout {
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
        amq: page.amq
        maxVideoHeight: page.compact ? page.height * 0.34 : page.height * 0.5
        Layout.fillWidth: true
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

      Item {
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

      AnswerBox {
        id: answerBox
        amq: page.amq
        Layout.fillWidth: true
        Layout.fillHeight: false
      }
      QuizActions {
        amq: page.amq
        compact: page.compact
        showChatButton: page.compact
        Layout.fillWidth: true
        onChatRequested: chatSheet.open = true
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
