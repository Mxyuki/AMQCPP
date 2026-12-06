import QtQuick
import QtQuick.Layouts
import Amq

// One saved account: tap the card to sign in, "Remove" to forget it.
RuSurface {
  id: card

  required property string username
  required property url avatar
  property bool busy: false

  signal chosen
  signal removeRequested

  implicitHeight: Theme.hitTarget + 2 * Theme.space3 + 4
  shadowSize: area.containsMouse ? Theme.shadowLarge : Theme.shadow
  x: area.containsMouse ? -1 : 0
  y: x
  opacity: enabled ? 1 : 0.6
  activeFocusOnTab: true
  Accessible.role: Accessible.Button
  Accessible.name: qsTr("Sign in as %1").arg(username)
  Accessible.onPressAction: chosen()
  Keys.onReturnPressed: chosen()
  Keys.onSpacePressed: chosen()

  Behavior on x { NumberAnimation { duration: 200; easing.type: Easing.OutBack } }

  MouseArea {
    id: area
    anchors.fill: parent
    hoverEnabled: true
    cursorShape: Qt.PointingHandCursor
    onClicked: card.chosen()
  }

  Rectangle {
    anchors.fill: parent
    anchors.margins: -4
    radius: Theme.radiusSticker + 4
    color: "transparent"
    border.width: 2
    border.color: Theme.focus
    visible: card.activeFocus
  }

  RowLayout {
    anchors.fill: parent
    anchors.leftMargin: Theme.space3
    anchors.rightMargin: Theme.space2
    spacing: Theme.space3

    RuAvatar {
      name: card.username
      source: card.avatar
      size: 40
    }
    ColumnLayout {
      spacing: 0
      Layout.fillWidth: true

      RuText {
        text: card.username
        kind: "label"
        font.pixelSize: Theme.sizeMd
        elide: Text.ElideRight
        maximumLineCount: 1
        Layout.fillWidth: true
      }
      RuText {
        text: qsTr("Tap to sign in")
        kind: "meta"
        wrapMode: Text.NoWrap
        elide: Text.ElideRight
        Layout.fillWidth: true
      }
    }
    RuButton {
      text: qsTr("Remove")
      variant: "ghost"
      iconName: "trash"
      implicitHeight: Theme.hitTarget - 6
      onClicked: card.removeRequested()
    }
  }
}
