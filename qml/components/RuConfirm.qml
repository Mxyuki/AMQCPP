import QtQuick
import QtQuick.Layouts
import Amq

// A short question under a button, for actions that are easy to tap by mistake.
RuPopup {
  id: confirm

  property string text
  property string confirmText: qsTr("OK")

  signal confirmed

  padding: Theme.space3

  background: RuSurface {
    radius: Theme.radiusSticker
  }

  contentItem: ColumnLayout {
    spacing: Theme.space2

    RuText {
      text: confirm.text
      kind: "label"
      wrapMode: Text.NoWrap
    }
    RowLayout {
      spacing: Theme.space2
      Layout.alignment: Qt.AlignRight

      RuButton {
        text: qsTr("Cancel")
        variant: "ghost"
        onClicked: confirm.close()
      }
      RuButton {
        text: confirm.confirmText
        variant: "primary"
        onClicked: {
          confirm.close()
          confirm.confirmed()
        }
      }
    }
  }
}
