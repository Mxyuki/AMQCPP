import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// Choose a team. Each team is a colored badge with its number; the color alone never says which one it is.
RuPopup {
  id: picker

  required property AmqController amq

  readonly property var lobby: amq.lobby
  readonly property int columns: 5

  width: Math.min(360, Overlay.overlay ? Overlay.overlay.width - 2 * Theme.space3 : 360)
  height: Math.min(Overlay.overlay ? Overlay.overlay.height * 0.7 : 480, content.implicitHeight + 2 * padding)
  padding: Theme.space4
  margins: Theme.space3

  background: RuSurface {
    radius: Theme.radiusSticker
  }

  contentItem: RuFlickable {
    contentWidth: width
    contentHeight: content.implicitHeight

    ColumnLayout {
      id: content
      width: parent.width
      spacing: Theme.space3

      RuText {
        text: picker.lobby.selfTeam > 0 ? qsTr("You are in team %1").arg(picker.lobby.selfTeam) : qsTr("Pick a team")
        kind: "heading"
        Layout.fillWidth: true
      }
      GridLayout {
        columns: picker.columns
        columnSpacing: Theme.space2
        rowSpacing: Theme.space2
        Layout.fillWidth: true

        Repeater {
          model: picker.lobby.teamColors

          delegate: Item {
            id: team

            required property int index
            required property string modelData

            readonly property int number: index + 1
            readonly property bool mine: picker.lobby.selfTeam === number

            implicitWidth: 56
            implicitHeight: 48
            Layout.fillWidth: true
            activeFocusOnTab: true
            Accessible.role: Accessible.Button
            Accessible.name: qsTr("Team %1").arg(number)
            Accessible.checked: mine
            Keys.onReturnPressed: pick()
            Keys.onSpacePressed: pick()

            function pick() {
              picker.lobby.joinTeam(number)
              picker.close()
            }

            Rectangle {
              anchors.fill: parent
              radius: Theme.radiusSmall
              color: team.modelData
              border.width: team.mine ? 4 : Theme.outlineThin
              border.color: Theme.ink
            }
            Rectangle {
              anchors.fill: parent
              anchors.margins: -3
              radius: Theme.radiusSmall + 3
              color: "transparent"
              border.width: 2
              border.color: Theme.focus
              visible: team.activeFocus
            }
            RuText {
              anchors.centerIn: parent
              singleLine: true
              text: team.number
              kind: "title"
              font.pixelSize: Theme.sizeLg
              color: Theme.ink
              wrapMode: Text.NoWrap
            }
            MouseArea {
              anchors.fill: parent
              cursorShape: Qt.PointingHandCursor
              onClicked: team.pick()
            }
          }
        }
      }
      RuButton {
        visible: picker.lobby.selfTeam > 0
        text: qsTr("Leave my team")
        variant: "ghost"
        Layout.alignment: Qt.AlignRight
        onClicked: {
          picker.lobby.leaveTeam()
          picker.close()
        }
      }
    }
  }
}
