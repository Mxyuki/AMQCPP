import QtQuick
import QtQuick.Layouts
import Amq

// One person in the room: avatar, name, level. A check marks who is ready, a word marks the host.
Item {
  id: tile

  required property string name
  required property int level
  required property bool ready
  required property bool isHost
  required property bool isSelf
  required property url avatarUrl
  required property int team
  required property string teamColor

  property int avatarSize: 56
  property bool showReady: true

  signal clicked

  implicitHeight: column.implicitHeight + Theme.space2
  activeFocusOnTab: true
  Accessible.role: Accessible.Button
  Accessible.name: qsTr("%1, level %2%3%4%5").arg(name).arg(level)
      .arg(isHost ? qsTr(", host") : "").arg(showReady && ready ? qsTr(", ready") : "")
      .arg(team > 0 ? qsTr(", team %1").arg(team) : "")
  Accessible.onPressAction: clicked()
  Keys.onReturnPressed: clicked()
  Keys.onSpacePressed: clicked()

  Rectangle {
    anchors.fill: parent
    radius: Theme.radiusSticker
    color: tile.isSelf ? Theme.blond : "transparent"
    opacity: tile.isSelf ? 0.5 : 1
  }
  Rectangle {
    visible: tile.team > 0
    anchors.fill: parent
    radius: Theme.radiusSticker
    color: "transparent"
    border.width: 3
    border.color: tile.teamColor
  }
  Rectangle {
    anchors.fill: parent
    radius: Theme.radiusSticker
    color: "transparent"
    border.width: 2
    border.color: Theme.focus
    visible: tile.activeFocus
  }

  ColumnLayout {
    id: column
    anchors.horizontalCenter: parent.horizontalCenter
    anchors.top: parent.top
    anchors.topMargin: Theme.space1
    width: parent.width - Theme.space1
    spacing: 2

    Item {
      implicitWidth: tile.avatarSize
      implicitHeight: tile.avatarSize
      Layout.alignment: Qt.AlignHCenter

      RuAvatar {
        name: tile.name
        source: tile.avatarUrl
        size: tile.avatarSize
      }
      Rectangle {
        visible: tile.showReady && tile.ready
        x: tile.avatarSize - width + 2
        y: tile.avatarSize - height + 2
        width: 20
        height: 20
        radius: 10
        color: Theme.success
        border.width: Theme.outlineThin
        border.color: Theme.ink

        RuIcon {
          anchors.centerIn: parent
          name: "check"
          size: 12
          color: Theme.ink
        }
      }
    }
    RuText {
      text: tile.name
      kind: "label"
      horizontalAlignment: Text.AlignHCenter
      elide: Text.ElideRight
      maximumLineCount: 1
      Layout.fillWidth: true
    }
    RuText {
      visible: tile.team > 0
      text: qsTr("Team %1").arg(tile.team)
      kind: "meta"
      font.weight: Font.ExtraBold
      color: Theme.readable(tile.teamColor)
      Layout.alignment: Qt.AlignHCenter
    }
    RowLayout {
      spacing: Theme.space1
      Layout.alignment: Qt.AlignHCenter

      RuIcon {
        visible: tile.isHost
        name: "star"
        size: 12
        color: Theme.textSoft
      }
      RuText {
        text: tile.isHost ? qsTr("Host · Lv %1").arg(tile.level) : qsTr("Lv %1").arg(tile.level)
        kind: "meta"
        wrapMode: Text.NoWrap
      }
    }
  }

  MouseArea {
    anchors.fill: parent
    cursorShape: Qt.PointingHandCursor
    onClicked: tile.clicked()
  }
}
