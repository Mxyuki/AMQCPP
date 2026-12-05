import QtQuick
import Amq

// variant: default, primary, secondary, ghost, danger, confirm (the final click of a destructive flow)
Item {
  id: button

  property string text
  property string variant: "default"
  property string iconName
  property bool busy: false
  property bool iconOnly: false
  property string accessibleName

  signal clicked

  readonly property bool isGhost: variant === "ghost"
  readonly property bool isDanger: variant === "danger" || variant === "confirm"
  readonly property bool lifted: area.containsMouse && !area.pressed && !isGhost
  readonly property bool sunk: area.pressed && !isGhost
  readonly property color labelColor: {
    switch (variant) {
    case "confirm": return Theme.paper
    case "danger": return Theme.danger
    case "ghost": return Theme.textSoft
    default: return Theme.textMain
    }
  }

  readonly property real sidePadding: 18 + Theme.outline
  readonly property real leadWidth: kira.visible || icon.visible ? icon.size + row.spacing : 0

  // A round button for a lone icon; a label too long for the space it gets ends with an ellipsis.
  implicitWidth: iconOnly ? implicitHeight : leadWidth + label.implicitWidth + 2 * sidePadding
  implicitHeight: Theme.hitTarget
  opacity: enabled ? 1 : 0.5
  activeFocusOnTab: true
  Accessible.role: Accessible.Button
  Accessible.name: accessibleName.length > 0 ? accessibleName : text
  Accessible.onPressAction: trigger()

  function trigger() {
    if (enabled && !busy)
      clicked()
  }

  Keys.onPressed: event => {
    if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_Space) {
      trigger()
      event.accepted = true
    }
  }

  Rectangle {
    anchors.fill: parent
    anchors.margins: -4
    radius: height / 2
    color: "transparent"
    border.width: 2
    border.color: Theme.focus
    visible: button.activeFocus
  }

  RuSurface {
    id: face

    width: button.width
    height: button.height
    radius: height / 2
    fill: {
      if (button.variant === "primary") return Theme.star
      if (button.variant === "secondary") return Theme.sky
      if (button.variant === "confirm") return Theme.danger
      if (button.isGhost) return area.containsMouse ? Theme.mauveSoft : "transparent"
      return Theme.paper
    }
    outlineColor: button.isGhost ? "transparent" : (button.isDanger ? Theme.danger : Theme.ink)
    shadowColor: outlineColor
    shadowSize: button.isGhost || button.sunk ? 0 : (button.lifted ? Theme.shadow : Theme.shadowSmall)
    x: button.sunk ? Theme.shadowSmall : (button.lifted ? -1 : 0)
    y: x
    rotation: button.lifted ? -1 : 0

    Behavior on x { NumberAnimation { duration: 200; easing.type: Easing.OutBack } }
    Behavior on rotation { NumberAnimation { duration: 200; easing.type: Easing.OutBack } }
    Behavior on fill { ColorAnimation { duration: Theme.durationFast } }

    Row {
      id: row
      anchors.centerIn: parent
      spacing: Theme.space2

      RuKira {
        id: kira
        visible: button.busy
        spinning: button.busy
        anchors.verticalCenter: parent.verticalCenter
      }
      RuIcon {
        id: icon
        visible: button.iconName.length > 0 && !button.busy
        name: button.iconName
        color: button.labelColor
        anchors.verticalCenter: parent.verticalCenter
      }
      RuText {
        id: label
        visible: !button.iconOnly
        width: Math.min(implicitWidth, Math.max(0, button.width - button.leadWidth - 2 * button.sidePadding))
        singleLine: true
        elide: Text.ElideRight
        text: button.text
        color: button.labelColor
        wrapMode: Text.NoWrap
        font.family: button.variant === "primary" ? Theme.fontTitle : Theme.fontText
        font.weight: button.variant === "primary" ? Font.Normal : Font.ExtraBold
        font.pixelSize: Theme.sizeSm
        anchors.verticalCenter: parent.verticalCenter
      }
    }
  }

  MouseArea {
    id: area
    anchors.fill: parent
    hoverEnabled: true
    cursorShape: button.enabled ? Qt.PointingHandCursor : Qt.ForbiddenCursor
    onClicked: button.trigger()
  }
}
