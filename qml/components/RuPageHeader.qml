import QtQuick
import QtQuick.Layouts
import Amq

// Where am I (title), what is this (note). The star marker sits behind the lower half of the title.
ColumnLayout {
  id: header

  property string title
  property string note
  property int titleSize: Theme.size2xl

  spacing: 2

  Item {
    implicitWidth: title.implicitWidth
    implicitHeight: title.implicitHeight
    Layout.alignment: Qt.AlignLeft
    Layout.maximumWidth: header.width

    Rectangle {
      x: -6
      y: parent.height - height - 4
      width: parent.width + 14
      height: title.font.pixelSize * 0.42
      radius: 4
      rotation: -1
      color: Theme.star
    }
    RuText {
      id: title
      kind: "display"
      text: header.title
      width: parent.width
      font.pixelSize: header.titleSize
      Accessible.role: Accessible.Heading
    }
  }
  RuText {
    visible: header.note.length > 0
    kind: "note"
    text: header.note
    Layout.fillWidth: true
  }
}
