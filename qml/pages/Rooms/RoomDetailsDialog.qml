import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// Every setting of a room, in groups: songs, timing, difficulty, rules. Read before joining.
Popup {
  id: dialog

  required property AmqController amq

  property string roomName
  property var sections: []

  function show(roomId, name) {
    roomName = name
    sections = amq.rooms.describe(roomId)
    open()
  }

  modal: true
  focus: true
  parent: Overlay.overlay
  x: Math.round((parent.width - width) / 2)
  y: Math.round(Theme.safeTop + (parent.height - Theme.safeTop - Theme.safeBottom - height) / 2)
  width: Math.min(460, Overlay.overlay ? Overlay.overlay.width - 2 * Theme.space4 : 460)
  height: Math.min(content.implicitHeight + 2 * Theme.space5 + footer.implicitHeight,
                   Overlay.overlay ? (Overlay.overlay.height - Theme.safeTop - Theme.safeBottom) - 2 * Theme.space4 : 640)
  padding: 0
  closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

  Overlay.modal: Rectangle { color: Theme.overlay }

  enter: Transition {
    ParallelAnimation {
      NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.durationFast }
      NumberAnimation { property: "scale"; from: 0.9; to: 1; duration: Theme.durationPop; easing.type: Easing.OutBack }
    }
  }

  background: RuSurface {
    radius: Theme.radiusLarge
    shadowSize: Theme.shadowLarge
  }

  contentItem: ColumnLayout {
    spacing: 0

    RuFlickable {
      contentWidth: width
      contentHeight: content.implicitHeight + 2 * Theme.space5
      Layout.fillWidth: true
      Layout.fillHeight: true

      ColumnLayout {
        id: content
        x: Theme.space5
        y: Theme.space5
        width: parent.width - 2 * Theme.space5
        spacing: Theme.space4

        RuText {
          text: qsTr("%1: settings").arg(dialog.roomName)
          kind: "title"
          font.pixelSize: Theme.sizeLg
          Layout.fillWidth: true
        }

        Repeater {
          model: dialog.sections

          delegate: ColumnLayout {
            id: group

            required property var modelData

            spacing: Theme.space1
            Layout.fillWidth: true

            RuText {
              text: group.modelData.title
              kind: "field"
              Layout.fillWidth: true
            }
            Rectangle {
              height: 1
              color: Theme.line
              Layout.fillWidth: true
            }
            Repeater {
              model: group.modelData.rows

              delegate: RowLayout {
                id: row

                required property var modelData

                spacing: Theme.space3
                Layout.fillWidth: true

                RuText {
                  text: row.modelData.label
                  kind: "meta"
                  Layout.preferredWidth: 130
                  Layout.alignment: Qt.AlignTop
                }
                RuText {
                  text: row.modelData.value
                  kind: "body"
                  font.pixelSize: Theme.sizeSm
                  Layout.fillWidth: true
                }
              }
            }
          }
        }
      }
    }

    RowLayout {
      id: footer
      Layout.fillWidth: true
      Layout.margins: Theme.space4

      Item {
        Layout.fillWidth: true
      }
      RuButton {
        text: qsTr("Close")
        variant: "primary"
        onClicked: dialog.close()
      }
    }
  }
}
