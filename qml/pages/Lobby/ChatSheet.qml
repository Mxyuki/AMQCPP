import QtQuick
import QtQuick.Layouts
import Amq

// The chat on a phone: it only appears when asked for, as a sheet over the lower part of the screen.
Item {
  id: sheet

  required property AmqController amq

  property bool open: false

  readonly property int sheetHeight: Math.min(height * 0.8, 560)

  visible: opacity > 0
  opacity: open ? 1 : 0
  z: 20

  Behavior on opacity { NumberAnimation { duration: Theme.durationFast } }

  Keys.onEscapePressed: open = false

  Rectangle {
    anchors.fill: parent
    color: Theme.overlay

    MouseArea {
      anchors.fill: parent
      onClicked: sheet.open = false
    }
  }

  RuSurface {
    width: parent.width
    height: sheet.sheetHeight
    y: sheet.open ? parent.height - height : parent.height
    radius: Theme.radiusLarge
    shadowSize: 0

    Behavior on y { NumberAnimation { duration: Theme.durationPop; easing.type: Easing.OutCubic } }

    ColumnLayout {
      anchors.fill: parent
      anchors.margins: Theme.space3
      spacing: Theme.space2

      RowLayout {
        Layout.fillWidth: true

        RuText {
          text: qsTr("Chat")
          kind: "title"
          Layout.fillWidth: true
        }
        RuButton {
          text: qsTr("Close")
          variant: "ghost"
          iconName: "close"
          onClicked: sheet.open = false
        }
      }
      ChatView {
        amq: sheet.amq
        Layout.fillWidth: true
        Layout.fillHeight: true
      }
    }
  }
}
