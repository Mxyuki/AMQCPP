import QtQuick
import QtQuick.Layouts
import Amq

// A member of the themed team, with a kick button for the team's host.
Rectangle {
  id: member

  property string name
  property bool kickable

  signal kickRequested

  implicitWidth: row.implicitWidth + 2 * Theme.space2
  implicitHeight: Math.max(row.implicitHeight + Theme.space1, kickable ? Theme.hitTarget * 0.75 : 0)
  radius: Theme.radiusPill
  color: Theme.sunken
  border.width: Theme.outlineThin
  border.color: Theme.lineStrong

  RowLayout {
    id: row
    anchors.centerIn: parent
    spacing: Theme.space1

    RuText {
      text: member.name
      kind: "label"
      wrapMode: Text.NoWrap
    }
    RuIcon {
      visible: member.kickable
      name: "close"
      size: 12
      color: Theme.danger

      MouseArea {
        anchors.fill: parent
        anchors.margins: -Theme.space2
        cursorShape: Qt.PointingHandCursor
        onClicked: kickConfirm.open()
      }
    }
  }

  RuDialog {
    id: kickConfirm
    title: qsTr("Kick %1?").arg(member.name)
    text: qsTr("They leave your team.")
    confirmText: qsTr("Kick")
    onConfirmed: member.kickRequested()
  }
}
