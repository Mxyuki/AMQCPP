import QtQuick
import QtQuick.Layouts
import Amq

// One player's turn: avatar, name, and what they answered. While guessing it only says who has answered; once the
// answers are in, it shows the answer itself, and at the reveal whether it was right (a mark, never just a color).
// A teammate's card shows the whole answer, season included, and a tap answers with it.
RuSurface {
  id: card

  required property string name
  required property int level
  required property url avatarUrl
  required property int score
  required property bool answered
  required property bool answerShown
  required property string answer
  required property bool resultKnown
  required property bool correct
  required property bool isSelf
  required property bool inGame
  required property int team
  required property string teamColor
  required property var usedHints

  property bool fullAnswer: false
  property bool pickable: false

  signal picked

  readonly property color resultColor: !resultKnown ? Theme.ink : (correct ? Theme.success : Theme.danger)
  readonly property bool inTeam: team > 0
  readonly property color stateColor: inTeam ? teamColor : resultColor
  readonly property string answerText: {
    if (!inGame)
      return qsTr("Left the game")
    if (answerShown)
      return answer.length > 0 ? answer : qsTr("No answer")
    return answered ? qsTr("Answered") : qsTr("Thinking…")
  }

  // Room for the name and two lines of answer, so every card has the same height; a full answer makes it grow.
  readonly property int cardHeight: 76
  readonly property int fullAnswerLines: 8

  implicitHeight: fullAnswer ? Math.max(cardHeight, body.implicitHeight + 2 * Theme.space2) : cardHeight
  shadowSize: Theme.shadowSmall
  outlineColor: stateColor
  shadowColor: stateColor
  fill: resultKnown ? Qt.tint(isSelf ? Theme.blond : Theme.paper, Qt.rgba(resultColor.r, resultColor.g, resultColor.b, 0.16))
                    : (isSelf ? Theme.blond : Theme.paper)
  opacity: inGame ? 1 : 0.6
  Accessible.role: pickable ? Accessible.Button : Accessible.ListItem
  Accessible.onPressAction: if (pickable) picked()
  Accessible.name: qsTr("%1: %2%3").arg(name).arg(answerText)
      .arg(resultKnown ? (correct ? qsTr(", correct") : qsTr(", wrong")) : "")

  MouseArea {
    anchors.fill: parent
    enabled: card.pickable
    cursorShape: Qt.PointingHandCursor
    onClicked: card.picked()
  }
  RowLayout {
    id: body
    anchors.fill: parent
    anchors.margins: Theme.space2
    spacing: Theme.space2

    RuAvatar {
      name: card.name
      source: card.avatarUrl
      size: 40
      Layout.alignment: Qt.AlignTop
    }
    ColumnLayout {
      spacing: 0
      Layout.fillWidth: true

      RowLayout {
        spacing: Theme.space1
        Layout.fillWidth: true

        RuText {
          text: card.name
          kind: "label"
          elide: Text.ElideRight
          maximumLineCount: 1
          Layout.fillWidth: true
        }
        RuText {
          visible: card.inTeam
          text: qsTr("T%1").arg(card.team)
          Accessible.name: qsTr("Team %1").arg(card.team)
          kind: "meta"
          font.weight: Font.ExtraBold
          color: Theme.readable(card.teamColor)
          wrapMode: Text.NoWrap
        }
        HintMarks {
          hintIds: card.usedHints
        }
        RuIcon {
          visible: card.resultKnown
          name: card.correct ? "check" : "close"
          size: 14
          color: card.resultColor
        }
        RuIcon {
          visible: !card.resultKnown && card.answered && !card.answerShown
          name: "check"
          size: 14
          color: Theme.textSoft
        }
      }
      RuText {
        text: card.answerText
        kind: "body"
        font.pixelSize: Theme.sizeSm
        color: card.answerShown ? Theme.textMain : Theme.textFaint
        font.italic: !card.answerShown
        lineHeight: 1.1
        wrapMode: Text.Wrap
        maximumLineCount: card.fullAnswer ? card.fullAnswerLines : 2
        elide: Text.ElideRight
        Layout.fillWidth: true
      }
    }
    RuText {
      text: card.score
      kind: "mono"
      font.pixelSize: Theme.sizeMd
      wrapMode: Text.NoWrap
      Layout.alignment: Qt.AlignTop
      Accessible.name: qsTr("%1 points").arg(card.score)
    }
  }
}
