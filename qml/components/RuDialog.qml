import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// A taped notebook sheet that asks before something destructive. Focus starts on the safe button.
Popup {
  id: dialog

  property string title
  property string text
  property string keepText: qsTr("Keep it")
  property string confirmText

  signal confirmed

  modal: true
  focus: true
  parent: Overlay.overlay
  x: Math.round((parent.width - width) / 2)
  y: Math.round(Theme.safeTop + (parent.height - Theme.safeTop - Theme.safeBottom - height) / 2)
  width: Math.min(440, Overlay.overlay ? Overlay.overlay.width - 2 * Theme.space4 : 440)
  padding: 0
  closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
  onOpened: keepButton.forceActiveFocus()

  Overlay.modal: Rectangle { color: Theme.overlay }

  enter: Transition {
    ParallelAnimation {
      NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.durationFast }
      NumberAnimation { property: "scale"; from: 0.9; to: 1; duration: Theme.durationPop; easing.type: Easing.OutBack }
    }
  }
  exit: Transition {
    NumberAnimation { property: "opacity"; to: 0; duration: Theme.durationFast }
  }

  background: Item {
    RuSurface {
      anchors.fill: parent
      radius: Theme.radiusLarge
      shadowSize: Theme.shadowLarge
    }
    RuTape {
      x: parent.width / 2 - width / 2
      y: -height / 2
      tint: Theme.tapeStrawberry
    }
  }

  contentItem: ColumnLayout {
    spacing: Theme.space4

    RuText {
      text: dialog.title
      kind: "heading"
      font.pixelSize: Theme.sizeXl
      font.family: Theme.fontTitle
      font.weight: Font.Normal
      Layout.fillWidth: true
      Layout.margins: Theme.space5
      Layout.bottomMargin: 0
      Accessible.role: Accessible.Heading
    }
    RuText {
      text: dialog.text
      Layout.fillWidth: true
      Layout.leftMargin: Theme.space5
      Layout.rightMargin: Theme.space5
    }
    Rectangle {
      height: 2
      color: Theme.lineStrong
      Layout.fillWidth: true
      Layout.leftMargin: Theme.space5
      Layout.rightMargin: Theme.space5
    }
    RowLayout {
      spacing: Theme.space3
      Layout.alignment: Qt.AlignRight
      Layout.rightMargin: Theme.space5
      Layout.bottomMargin: Theme.space5

      RuButton {
        id: keepButton
        text: dialog.keepText
        onClicked: dialog.close()
      }
      RuButton {
        text: dialog.confirmText
        variant: "confirm"
        onClicked: {
          dialog.close()
          dialog.confirmed()
        }
      }
    }
  }
}
