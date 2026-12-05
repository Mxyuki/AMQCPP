import QtQuick
import QtQuick.Layouts
import Amq

// kind: info, success, warning, danger. Color is never the only signal: each kind has an icon and a title.
RuSurface {
  id: notice

  property string kind: "info"
  property string title
  property string text
  default property alias actions: actionRow.data

  readonly property color accent: {
    switch (kind) {
    case "success": return Theme.success
    case "warning": return Theme.warning
    case "danger": return Theme.danger
    default: return Theme.focus
    }
  }
  readonly property string iconName: {
    switch (kind) {
    case "success": return "check"
    case "warning":
    case "danger": return "alert"
    default: return "info"
    }
  }

  radius: Theme.radiusSmall
  outlineWidth: Theme.outlineThin
  shadowSize: 0
  implicitHeight: body.implicitHeight + 2 * Theme.space3
  Accessible.role: Accessible.AlertMessage
  Accessible.name: title

  Rectangle {
    width: 4
    height: parent.height - 2 * Theme.outlineThin
    x: Theme.outlineThin
    y: Theme.outlineThin
    color: notice.accent
  }

  RowLayout {
    id: body
    anchors.fill: parent
    anchors.margins: Theme.space3
    anchors.leftMargin: Theme.space4
    spacing: Theme.space3

    RuIcon {
      name: notice.iconName
      color: notice.accent
      size: 18
      Layout.alignment: Qt.AlignTop
    }
    ColumnLayout {
      spacing: 2
      Layout.fillWidth: true

      RuText {
        text: notice.title
        kind: "label"
        font.pixelSize: Theme.sizeMd
        Layout.fillWidth: true
      }
      RuText {
        visible: notice.text.length > 0
        text: notice.text
        kind: "body"
        font.pixelSize: Theme.sizeSm
        color: Theme.textSoft
        Layout.fillWidth: true
      }
      Row {
        id: actionRow
        spacing: Theme.space2
        visible: children.length > 0
        topPadding: visible ? Theme.space2 : 0
      }
    }
  }
}
