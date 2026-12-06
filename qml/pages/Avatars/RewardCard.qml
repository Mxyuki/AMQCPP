import QtQuick
import QtQuick.Layouts
import Amq

// One prize of a roll. It waits face down, showing its tier's ticket, then flips to show what was won; epic and
// legendary prizes keep glowing.
Item {
  id: card

  property var reward: ({})
  property bool revealed: false

  readonly property int tier: reward.tier || 1
  readonly property color tierColor: Theme.tierColor(tier)
  readonly property bool rare: tier >= 3
  property real flip: 0

  onRevealedChanged: {
    if (revealed)
      flipAnimation.restart()
    else
      flip = 0
  }

  SequentialAnimation {
    id: flipAnimation
    NumberAnimation { target: card; property: "flip"; from: 0; to: 180; duration: 420; easing.type: Easing.InOutCubic }
    ScriptAction { script: if (card.rare) pop.restart() }
  }

  SequentialAnimation {
    id: pop
    NumberAnimation { target: card; property: "scale"; to: 1.12; duration: 120; easing.type: Easing.OutQuad }
    NumberAnimation { target: card; property: "scale"; to: 1; duration: 380; easing.type: Easing.OutBack }
  }

  // The halo behind a rare prize.
  Rectangle {
    anchors.centerIn: parent
    width: parent.width * 1.12
    height: parent.height * 1.08
    radius: Theme.radiusSticker
    color: card.tierColor
    visible: card.rare && card.flip > 90
    opacity: 0.35

    SequentialAnimation on opacity {
      running: card.rare && card.flip > 90
      loops: Animation.Infinite
      NumberAnimation { from: 0.15; to: 0.6; duration: 700; easing.type: Easing.InOutSine }
      NumberAnimation { from: 0.6; to: 0.15; duration: 700; easing.type: Easing.InOutSine }
    }
  }

  Rectangle {
    id: back
    anchors.fill: parent
    visible: card.flip <= 90
    radius: Theme.radiusSmall
    color: Theme.gachaNight
    border.width: 3
    border.color: card.tierColor
    transform: Rotation {
      origin.x: back.width / 2
      origin.y: back.height / 2
      axis { x: 0; y: 1; z: 0 }
      angle: card.flip
    }

    RuPicture {
      anchors.centerIn: parent
      source: Cdn.ticket(card.tier, 200)
      size: Math.min(parent.width, parent.height) * 0.6
    }
  }

  Rectangle {
    id: front
    anchors.fill: parent
    visible: card.flip > 90
    radius: Theme.radiusSmall
    color: Theme.paper
    border.width: 3
    border.color: card.tierColor
    clip: true
    transform: Rotation {
      origin.x: front.width / 2
      origin.y: front.height / 2
      axis { x: 0; y: 1; z: 0 }
      angle: card.flip - 180
    }

    Item {
      id: stage
      x: 3
      y: 3
      width: parent.width - 6
      height: parent.height - caption.height - 6
      clip: true

      Rectangle {
        anchors.fill: parent
        gradient: Gradient {
          GradientStop { position: 0; color: Qt.lighter(card.tierColor, 1.3) }
          GradientStop { position: 1; color: card.tierColor }
        }
      }
      Image {
        anchors.fill: parent
        source: card.reward.background || ""
        sourceSize.width: width * 2
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
      }
      AvatarFigure {
        visible: card.reward.avatarPicture === true
        anchors.fill: parent
        source: visible ? card.reward.picture : ""
        sizeModifier: card.reward.sizeModifier || 0
        animate: false
      }
      // Emotes and decorations are pictures of their own, shown whole.
      Image {
        visible: card.reward.avatarPicture !== true
        anchors.fill: parent
        anchors.margins: Theme.space2
        source: visible ? (card.reward.picture || "") : ""
        sourceSize.height: height * 2
        fillMode: Image.PreserveAspectFit
        asynchronous: true
      }
      Rectangle {
        visible: (card.reward.rhythm || 0) > 0
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: Theme.space1
        width: rhythmRow.implicitWidth + Theme.space2
        height: 22
        radius: height / 2
        color: Theme.paper
        border.width: Theme.outlineThin
        border.color: Theme.ink

        RowLayout {
          id: rhythmRow
          anchors.centerIn: parent
          spacing: 2

          RuPicture {
            source: Cdn.currency("rhythm")
            size: 14
          }
          RuText {
            text: "+" + (card.reward.rhythm || 0)
            kind: "label"
            font.pixelSize: Theme.sizeXs
          }
        }
      }
    }

    ColumnLayout {
      id: caption
      x: Theme.space1 + 3
      y: parent.height - height - 3
      width: parent.width - 2 * (Theme.space1 + 3)
      spacing: 0

      RuText {
        text: card.reward.subtitle ? card.reward.subtitle : (card.reward.kind || "")
        kind: "meta"
        font.pixelSize: Theme.sizeXs
        singleLine: true
        wrapMode: Text.NoWrap
        elide: Text.ElideRight
        Layout.fillWidth: true
      }
      RuText {
        text: card.reward.title || ""
        kind: "label"
        singleLine: true
        wrapMode: Text.NoWrap
        elide: Text.ElideRight
        Layout.fillWidth: true
        Layout.bottomMargin: 2
      }
    }
  }

  Repeater {
    model: card.rare && card.flip > 90 ? 3 : 0

    delegate: RuKira {
      required property int index
      size: 14 + index * 4
      spinning: true
      x: [card.width - size * 0.6, -size * 0.4, card.width * 0.7][index]
      y: [-size * 0.4, card.height * 0.35, card.height - size * 0.6][index]
    }
  }
}
