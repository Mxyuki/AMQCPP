import QtQuick
import QtQuick.Layouts
import Amq

// The badges as AMQ shows them: the main one big in the middle, four small ones on each side in two rows.
RowLayout {
  id: badges

  property string centerBadge
  property var leftBadges: []
  property var rightBadges: []

  readonly property int smallSize: 36
  readonly property int bigSize: 72

  component SideBadges: GridLayout {
    property var urls: []

    columns: 2
    columnSpacing: Theme.space1
    rowSpacing: Theme.space1

    Repeater {
      model: parent.urls

      delegate: Image {
        required property string modelData

        source: modelData
        sourceSize: Qt.size(2 * badges.smallSize, 2 * badges.smallSize)
        Layout.preferredWidth: badges.smallSize
        Layout.preferredHeight: badges.smallSize
        fillMode: Image.PreserveAspectFit
        asynchronous: true
        Accessible.ignored: true
      }
    }
  }

  spacing: Theme.space3

  SideBadges {
    urls: badges.leftBadges
  }
  Image {
    source: badges.centerBadge
    sourceSize: Qt.size(2 * badges.bigSize, 2 * badges.bigSize)
    Layout.preferredWidth: badges.bigSize
    Layout.preferredHeight: badges.bigSize
    fillMode: Image.PreserveAspectFit
    asynchronous: true
    Accessible.ignored: true
  }
  SideBadges {
    urls: badges.rightBadges
  }
}
