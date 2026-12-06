import QtQuick
import QtQuick.Layouts
import QtQuick.Shapes
import QtQuick.Window
import Amq

// One player at full size, as AMQ seats them: their background, their avatar standing as they are (thinking,
// waiting, right, wrong, confused), level and score on top, lives down the right side, and the answer just above
// the name plate.
Item {
  id: seat

  required property string name
  required property int level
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
  required property url poseUrl
  required property url backgroundUrl
  required property var usedHints
  required property int sizeModifier

  property bool livesMode: false
  property int maxLives: 0
  property bool animate: true
  // Each seat breathes a little out of step with its neighbours.
  property int phase: 0

  readonly property color resultColor: !resultKnown ? Theme.ink : (correct ? Theme.success : Theme.danger)
  readonly property color frameColor: team > 0 && !resultKnown ? teamColor : resultColor
  readonly property int plateHeight: nameColumn.implicitHeight + 2 * Theme.space1
  readonly property int lives: Math.min(score, maxLives)
  readonly property int livesShown: Math.min(5, maxLives)
  readonly property real feetBehindPlate: 0.4

  opacity: inGame ? 1 : 0.55
  Accessible.role: Accessible.ListItem
  Accessible.name: qsTr("%1, level %2: %3").arg(name).arg(level)
      .arg(answerShown ? (answer.length > 0 ? answer : qsTr("No answer")) : (answered ? qsTr("Answered") : qsTr("Thinking…")))

  RuSurface {
    id: frame
    anchors.fill: parent
    radius: Theme.radiusSmall
    fill: Theme.sunken
    outlineColor: seat.frameColor
    shadowColor: seat.frameColor
    shadowSize: Theme.shadowSmall
    outlineWidth: seat.resultKnown ? Theme.outline + 1 : Theme.outline
  }

  // The background fills the rounded frame through a shape, which needs no shader effect.
  Image {
    id: backdrop
    width: frame.width - 2 * frame.outlineWidth
    height: frame.height - 2 * frame.outlineWidth
    source: seat.backgroundUrl
    sourceSize: Qt.size(width * Screen.devicePixelRatio, height * Screen.devicePixelRatio)
    fillMode: Image.PreserveAspectCrop
    asynchronous: true
    visible: false
  }
  Shape {
    x: frame.outlineWidth
    y: frame.outlineWidth
    width: backdrop.width
    height: backdrop.height
    visible: backdrop.status === Image.Ready
    preferredRendererType: Shape.CurveRenderer

    ShapePath {
      strokeColor: "transparent"
      fillItem: backdrop

      PathRectangle {
        width: backdrop.width
        height: backdrop.height
        radius: frame.radius - frame.outlineWidth
      }
    }
  }

  // The avatar stands behind the name plate, its feet hidden as on AMQ.
  Item {
    id: figureFrame
    x: frame.outlineWidth
    y: frame.outlineWidth
    width: parent.width - 2 * frame.outlineWidth
    height: parent.height - 2 * frame.outlineWidth - seat.plateHeight * seat.feetBehindPlate
    clip: true

    AvatarFigure {
      id: figure
      anchors.fill: parent
      source: seat.poseUrl
      sizeModifier: seat.sizeModifier
      animate: seat.animate && seat.inGame
      phase: seat.phase
    }
    RuAvatar {
      anchors.centerIn: parent
      visible: !figure.ready
      name: seat.name
      size: Math.min(parent.width, parent.height) * 0.5
    }
  }

  RowLayout {
    x: frame.outlineWidth + Theme.space1
    y: frame.outlineWidth + Theme.space1
    width: parent.width - 2 * (frame.outlineWidth + Theme.space1)
    spacing: Theme.space1

    RuChip {
      text: qsTr("Lv %1").arg(seat.level)
      color: Theme.paper
    }
    Item {
      Layout.fillWidth: true
    }
    HintMarks {
      hintIds: seat.usedHints
      size: 14
    }
    RuChip {
      visible: !seat.livesMode
      text: seat.score
      color: seat.resultKnown && seat.correct ? Theme.scoopMint : Theme.blond
      Accessible.name: qsTr("%1 points").arg(seat.score)
    }
  }

  Column {
    visible: seat.livesMode && seat.livesShown > 0
    anchors.right: parent.right
    anchors.rightMargin: frame.outlineWidth + Theme.space1
    anchors.verticalCenter: figureFrame.verticalCenter
    spacing: Theme.space1
    Accessible.role: Accessible.StaticText
    Accessible.name: qsTr("%n life(s) left", "", seat.lives)

    Repeater {
      model: seat.livesShown

      delegate: Rectangle {
        required property int index
        readonly property bool alive: seat.livesShown - index <= seat.lives
        width: 22
        height: 22
        radius: 11
        color: alive ? Theme.scoopStrawberry : Theme.sunken
        border.width: Theme.outlineThin
        border.color: Theme.ink
        opacity: alive ? 1 : 0.45

        RuIcon {
          anchors.centerIn: parent
          name: "heart"
          size: 14
          color: parent.alive ? Theme.ink : Theme.textFaint
        }
      }
    }
  }

  Rectangle {
    visible: seat.answerShown
    anchors.horizontalCenter: parent.horizontalCenter
    anchors.bottom: plate.top
    anchors.bottomMargin: Theme.space1
    width: Math.min(parent.width - 2 * Theme.space2, answerText.implicitWidth + 2 * Theme.space2)
    height: answerText.implicitHeight + 2 * Theme.space1
    radius: Theme.radiusSmall
    color: seat.resultKnown ? Qt.tint(Theme.paper, Qt.rgba(seat.resultColor.r, seat.resultColor.g,
                                                           seat.resultColor.b, 0.25)) : Theme.paper
    border.width: Theme.outlineThin
    border.color: seat.resultColor

    RuText {
      id: answerText
      anchors.centerIn: parent
      width: Math.min(implicitWidth, seat.width - 4 * Theme.space2)
      text: seat.answer.length > 0 ? seat.answer : qsTr("No answer")
      kind: "label"
      font.pixelSize: Theme.sizeXs + 1
      horizontalAlignment: Text.AlignHCenter
      wrapMode: Text.Wrap
      maximumLineCount: 2
      elide: Text.ElideRight
      color: seat.answer.length > 0 ? Theme.textMain : Theme.textFaint
    }
  }

  Rectangle {
    id: plate
    x: frame.outlineWidth
    y: parent.height - height - frame.outlineWidth
    width: parent.width - 2 * frame.outlineWidth
    height: seat.plateHeight
    bottomLeftRadius: frame.radius - frame.outlineWidth
    bottomRightRadius: frame.radius - frame.outlineWidth
    color: seat.isSelf ? Theme.blond : Theme.paper

    Rectangle {
      width: parent.width
      height: Theme.outlineThin
      color: seat.frameColor
    }
    ColumnLayout {
      id: nameColumn
      anchors.centerIn: parent
      width: parent.width - 2 * Theme.space2
      spacing: 0

      RuText {
        text: seat.name
        kind: "label"
        horizontalAlignment: Text.AlignHCenter
        elide: Text.ElideRight
        maximumLineCount: 1
        Layout.fillWidth: true
      }
    }
  }
}
