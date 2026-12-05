import QtQuick
import QtQuick.Layouts
import Amq

// The protocol test tool: send any known socket command, watch every event. Wide: side by side. Phone: stacked.
Item {
  id: page

  required property AmqController amq

  readonly property bool compact: width < Theme.compactWidth
  readonly property int senderWidth: 440
  readonly property int compactLogHeight: 360

  RuFlickable {
    id: scroller
    anchors.fill: parent
    contentWidth: width
    contentHeight: layout.implicitHeight + Theme.shadowLarge

    GridLayout {
      id: layout
      columns: page.compact ? 1 : 2
      columnSpacing: Theme.space5
      rowSpacing: Theme.space5
      width: scroller.width - Theme.shadow

      CommandSender {
        amq: page.amq
        Layout.fillWidth: page.compact
        Layout.preferredWidth: page.compact ? -1 : page.senderWidth
        Layout.alignment: Qt.AlignTop
      }
      EventLog {
        amq: page.amq
        Layout.fillWidth: true
        Layout.preferredHeight: page.compact ? page.compactLogHeight : scroller.height - Theme.shadowLarge
        Layout.alignment: Qt.AlignTop
      }
    }
  }
}
