import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// What to leave out of the room list. Nothing is hidden until the person says so.
RuPopup {
  id: filters

  required property var filter

  readonly property int activeCount: (filter.hideFull ? 1 : 0) + (filter.hidePlaying ? 1 : 0)
      + (filter.hidePrivate ? 1 : 0) + (filter.friendsOnly ? 1 : 0)

  function clear() {
    filter.hideFull = false
    filter.hidePlaying = false
    filter.hidePrivate = false
    filter.friendsOnly = false
  }

  padding: Theme.space4
  margins: Theme.space3

  background: RuSurface {
    radius: Theme.radiusSticker
  }

  contentItem: ColumnLayout {
    spacing: Theme.space2

    RuText {
      text: qsTr("Show rooms")
      kind: "heading"
      Layout.fillWidth: true
    }
    RuCheck {
      text: qsTr("Hide full rooms")
      checked: filters.filter.hideFull
      onToggled: filters.filter.hideFull = checked
      Layout.fillWidth: true
    }
    RuCheck {
      text: qsTr("Hide rooms already playing")
      checked: filters.filter.hidePlaying
      onToggled: filters.filter.hidePlaying = checked
      Layout.fillWidth: true
    }
    RuCheck {
      text: qsTr("Hide private rooms")
      checked: filters.filter.hidePrivate
      onToggled: filters.filter.hidePrivate = checked
      Layout.fillWidth: true
    }
    RuCheck {
      text: qsTr("Only rooms with friends")
      checked: filters.filter.friendsOnly
      onToggled: filters.filter.friendsOnly = checked
      Layout.fillWidth: true
    }
    RuButton {
      visible: filters.activeCount > 0
      text: qsTr("Clear filters")
      variant: "ghost"
      Layout.alignment: Qt.AlignRight
      onClicked: filters.clear()
    }
  }
}
