import QtQuick
import QtQuick.Layouts
import Amq

// A destination that isn't built yet. It says so with a badge, so nobody expects it to open.
RuSurface {
  id: card

  property string iconName
  property string title
  property string note
  property real tilt: 0

  implicitHeight: body.implicitHeight + 2 * Theme.space4
  rotation: tilt
  Accessible.role: Accessible.StaticText
  Accessible.name: qsTr("%1, coming soon. %2").arg(title).arg(note)

  ColumnLayout {
    id: body
    anchors.fill: parent
    anchors.margins: Theme.space4
    spacing: Theme.space2

    RowLayout {
      spacing: Theme.space3
      Layout.fillWidth: true

      Rectangle {
        width: Theme.hitTarget
        height: Theme.hitTarget
        radius: Theme.radiusSmall
        color: Theme.mauve
        border.width: Theme.outlineThin
        border.color: Theme.ink

        RuIcon {
          anchors.centerIn: parent
          name: card.iconName
          size: 20
        }
      }
      RuText {
        text: card.title
        kind: "heading"
        Layout.fillWidth: true
      }
      Rectangle {
        implicitWidth: soon.implicitWidth + 2 * Theme.space3
        implicitHeight: soon.implicitHeight + Theme.space1
        radius: Theme.radiusPill
        color: Theme.blond
        border.width: Theme.outlineThin
        border.color: Theme.ink

        RuText {
          id: soon
          anchors.centerIn: parent
          text: qsTr("Soon")
          kind: "label"
          font.pixelSize: Theme.sizeXs
          wrapMode: Text.NoWrap
        }
      }
    }
    RuText {
      text: card.note
      kind: "body"
      color: Theme.textSoft
      Layout.fillWidth: true
    }
  }
}
