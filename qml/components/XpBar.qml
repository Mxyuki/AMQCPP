import QtQuick
import QtQuick.Layouts
import Amq

// The player's level on a badge, and the experience gathered toward the next one.
RowLayout {
  id: xp

  property int level
  property int current
  property int total
  property real ratio

  spacing: Theme.space2

  Rectangle {
    implicitWidth: Math.max(implicitHeight, levelText.implicitWidth + 2 * Theme.space2)
    implicitHeight: 28
    radius: height / 2
    color: Theme.star
    border.width: Theme.outline
    border.color: Theme.ink

    RuText {
      id: levelText
      anchors.centerIn: parent
      text: xp.level
      kind: "label"
      font.family: Theme.fontTitle
      font.weight: Font.Normal
      wrapMode: Text.NoWrap
    }
  }
  Item {
    implicitHeight: 18
    Layout.fillWidth: true

    RuProgress {
      anchors.fill: parent
      value: xp.ratio
    }
    RuText {
      anchors.centerIn: parent
      text: qsTr("%1 / %2 XP").arg(xp.current.toLocaleString(Qt.locale(), "f", 0))
                              .arg(xp.total.toLocaleString(Qt.locale(), "f", 0))
      kind: "meta"
      font.pixelSize: Theme.sizeXs
      color: Theme.textMain
      wrapMode: Text.NoWrap
    }
  }
}
