import QtQuick
import QtQuick.Layouts
import Amq

// Who is watching. Folded to one line by default, because on a phone every line counts.
ColumnLayout {
  id: list

  required property AmqController amq

  property bool expanded: false

  signal profileRequested(string name)

  visible: amq.lobby.spectatorCount > 0
  spacing: Theme.space2

  RuButton {
    text: list.expanded ? qsTr("Hide spectators") : qsTr("%n watching", "", list.amq.lobby.spectatorCount)
    variant: "ghost"
    iconName: list.expanded ? "chevron-down" : "chevron-right"
    onClicked: list.expanded = !list.expanded
  }
  Flow {
    visible: list.expanded
    spacing: Theme.space2
    Layout.fillWidth: true
    Layout.preferredHeight: childrenRect.height

    Repeater {
      model: list.amq.lobby.spectators

      delegate: Item {
        id: entry

        required property string name
        required property url avatarUrl

        implicitWidth: row.implicitWidth
        implicitHeight: Theme.hitTarget - 4
        activeFocusOnTab: true
        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Open the profile of %1").arg(name)
        Keys.onReturnPressed: list.profileRequested(name)
        Keys.onSpacePressed: list.profileRequested(name)

        RowLayout {
          id: row
          anchors.verticalCenter: parent.verticalCenter
          spacing: Theme.space2

          RuAvatar {
            name: entry.name
            source: entry.avatarUrl
            size: 28
          }
          RuText {
            text: entry.name
            kind: "label"
            wrapMode: Text.NoWrap
          }
        }
        MouseArea {
          anchors.fill: parent
          cursorShape: Qt.PointingHandCursor
          onClicked: list.profileRequested(entry.name)
        }
      }
    }
  }
}
