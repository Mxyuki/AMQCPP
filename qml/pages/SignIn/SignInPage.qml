import QtQuick
import QtQuick.Layouts
import Amq

// Desktop: welcome on the left, notebook page on the right. Phone: the same, stacked and scrollable.
Item {
  id: page

  required property AmqController amq

  readonly property bool compact: width < Theme.compactWidth
  readonly property int gutter: compact ? Theme.space4 : Theme.space7
  readonly property int maxContentWidth: 980
  readonly property int panelMaxWidth: 480

  RuFlickable {
    id: scroller
    anchors.fill: parent
    contentWidth: width
    contentHeight: Math.max(height, layout.implicitHeight + 2 * page.gutter)

    GridLayout {
      id: layout
      columns: page.compact ? 1 : 2
      columnSpacing: Theme.space7
      rowSpacing: Theme.space5
      width: Math.min(page.width - 2 * page.gutter, page.maxContentWidth)
      anchors.horizontalCenter: parent.horizontalCenter
      y: Math.max(page.gutter, (scroller.contentHeight - implicitHeight) / 2)

      SignInBrand {
        compact: page.compact
        Layout.fillWidth: true
        Layout.alignment: Qt.AlignVCenter
      }
      SignInPanel {
        amq: page.amq
        Layout.fillWidth: true
        Layout.maximumWidth: page.panelMaxWidth
        Layout.preferredWidth: page.panelMaxWidth
        Layout.alignment: page.compact ? Qt.AlignHCenter : Qt.AlignVCenter
        Layout.rightMargin: Theme.shadow
        Layout.topMargin: Theme.space2
      }
    }
  }
}
