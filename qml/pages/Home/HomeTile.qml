import QtQuick
import QtQuick.Layouts
import Amq

// A way into one part of the app: its name and a short note, with AMQ's art peeking in from the right.
Item {
  id: tile

  property string title
  property string note
  property url art
  property string iconName
  property color fill: Theme.paper

  signal clicked

  readonly property bool lifted: area.containsMouse && !area.pressed
  readonly property bool sunk: area.pressed
  // AMQ's category art is a tall picture with the characters in its lower part: a width of 80% of the box height
  // shows them from the head down.
  readonly property real artWidth: height * 0.8

  implicitHeight: 128
  activeFocusOnTab: true
  Accessible.role: Accessible.Button
  Accessible.name: title
  Accessible.onPressAction: clicked()
  Keys.onPressed: event => {
    if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_Space) {
      tile.clicked()
      event.accepted = true
    }
  }

  RuSurface {
    id: card
    width: tile.width
    height: tile.height
    fill: tile.fill
    shadowSize: tile.sunk ? 0 : (tile.lifted ? Theme.shadowLarge : Theme.shadow)
    x: tile.sunk ? Theme.shadow : (tile.lifted ? -1 : 0)
    y: x

    Behavior on x { NumberAnimation { duration: 200; easing.type: Easing.OutBack } }

    // Kept clear of the rounded corners, so a plain clip never shows past the outline.
    Item {
      id: artFrame
      visible: tile.art.toString().length > 0
      x: parent.width - width - card.radius
      y: card.outlineWidth
      width: tile.artWidth
      height: parent.height - 2 * card.outlineWidth
      clip: true

      Image {
        width: parent.width
        height: parent.height + card.outlineWidth
        source: tile.art
        sourceSize.width: width * 2
        fillMode: Image.PreserveAspectCrop
        verticalAlignment: Image.AlignBottom
        asynchronous: true
        smooth: true
        mipmap: true
      }
    }

    ColumnLayout {
      anchors.left: parent.left
      anchors.right: artFrame.visible ? artFrame.left : parent.right
      anchors.verticalCenter: parent.verticalCenter
      anchors.leftMargin: Theme.space4
      anchors.rightMargin: Theme.space2
      spacing: Theme.space1

      RuIcon {
        visible: tile.iconName.length > 0
        name: tile.iconName
        size: 22
        Layout.bottomMargin: Theme.space1
      }
      RuText {
        text: tile.title
        kind: "heading"
        wrapMode: Text.Wrap
        maximumLineCount: 2
        elide: Text.ElideRight
        Layout.fillWidth: true
      }
      RuText {
        visible: tile.note.length > 0
        text: tile.note
        kind: "meta"
        color: Theme.textSoft
        wrapMode: Text.Wrap
        maximumLineCount: 2
        elide: Text.ElideRight
        Layout.fillWidth: true
      }
    }
  }

  MouseArea {
    id: area
    anchors.fill: parent
    hoverEnabled: true
    cursorShape: Qt.PointingHandCursor
    onClicked: tile.clicked()
  }
}
