import QtQuick
import QtQuick.Layouts
import Amq

// A big roll button: how many rolls, and what they cost in tickets (and tokens when aimed at a target).
Item {
  id: button

  property int amount: 1
  property int ticketCost
  property int tokenCost: 0
  property bool highlighted: false

  signal clicked

  readonly property bool lifted: area.containsMouse && !area.pressed && enabled
  readonly property bool sunk: area.pressed && enabled

  implicitHeight: 96
  opacity: enabled ? 1 : 0.5
  activeFocusOnTab: true
  Accessible.role: Accessible.Button
  Accessible.name: label.text
  Accessible.onPressAction: if (enabled) clicked()
  Keys.onReturnPressed: if (enabled) clicked()

  RuSurface {
    width: parent.width - Theme.shadowLarge
    height: parent.height - Theme.shadowLarge
    x: button.sunk ? Theme.shadow : (button.lifted ? -1 : 0)
    y: x
    radius: Theme.radiusLarge
    fill: button.highlighted ? Theme.strawberry : Theme.blond
    shadowSize: button.sunk ? 0 : (button.lifted ? Theme.shadowLarge : Theme.shadow)

    Behavior on x { NumberAnimation { duration: 200; easing.type: Easing.OutBack } }

    ColumnLayout {
      anchors.centerIn: parent
      spacing: Theme.space1

      RuText {
        id: label
        text: qsTr("%n roll(s)", "", button.amount)
        kind: "title"
        font.pixelSize: Theme.sizeXl
        horizontalAlignment: Text.AlignHCenter
        Layout.alignment: Qt.AlignHCenter
      }
      RowLayout {
        spacing: Theme.space1
        Layout.alignment: Qt.AlignHCenter

        RuPicture {
          source: Cdn.ticket(2, 30)
          fallbackIcon: "star"
          size: 22
        }
        RuText {
          text: button.ticketCost
          kind: "label"
        }
        RuPicture {
          visible: button.tokenCost > 0
          source: Cdn.badge("avatar-token.webp", 50)
          fallbackIcon: "diamond"
          size: 22
          Layout.leftMargin: Theme.space2
        }
        RuText {
          visible: button.tokenCost > 0
          text: button.tokenCost
          kind: "label"
        }
      }
    }
  }

  MouseArea {
    id: area
    anchors.fill: parent
    hoverEnabled: true
    enabled: button.enabled
    cursorShape: Qt.PointingHandCursor
    onClicked: button.clicked()
  }
}
