import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// Narrows the library: where the search looks, song types, the player's own games and anime list, the guess rate on
// the last answers given alone, and the order. The controls set their own value when used, so each one follows the
// filter through a Binding: clearing the filters shows on them too.
RuPopup {
  id: filters

  required property var library

  readonly property var values: library.filter
  readonly property int rateStep: 20
  readonly property int maxMembers: 12

  padding: Theme.space4
  width: Math.min(380, Overlay.overlay ? Overlay.overlay.width - 2 * Theme.space3 : 380)

  background: RuSurface {
    radius: Theme.radiusSticker
  }

  // The filters apply as they change; the footer stays in sight under the scrolling list to close the panel.
  contentItem: ColumnLayout {
    spacing: Theme.space3

    RuPopupBody {
      spacing: Theme.space3
      Layout.fillWidth: true
      Layout.fillHeight: true

      RuText {
        text: qsTr("Search in")
        kind: "field"
      }
      RuTabs {
        model: [qsTr("All"), qsTr("Anime"), qsTr("Song"), qsTr("Artist"), qsTr("Composer"), qsTr("Arranger")]
        Binding on currentIndex { value: filters.values.field }
        onCurrentIndexChanged: filters.library.setFilter("field", currentIndex)
        Layout.fillWidth: true
      }
      RuStepper {
        label: qsTr("Singers at most")
        from: 0
        to: filters.maxMembers
        fromText: qsTr("Any")
        Binding on value { value: filters.values.maxMembers }
        onMoved: filters.library.setFilter("maxMembers", value)
        Layout.fillWidth: true
      }

      RuText {
        text: qsTr("Types")
        kind: "field"
      }
      RowLayout {
        spacing: Theme.space4

        RuCheck {
          text: qsTr("OP")
          Binding on checked { value: filters.values.openings }
          onToggled: filters.library.setFilter("openings", checked)
        }
        RuCheck {
          text: qsTr("ED")
          Binding on checked { value: filters.values.endings }
          onToggled: filters.library.setFilter("endings", checked)
        }
        RuCheck {
          text: qsTr("INS")
          Binding on checked { value: filters.values.inserts }
          onToggled: filters.library.setFilter("inserts", checked)
        }
      }

      RuText {
        text: qsTr("Heard in my games")
        kind: "field"
      }
      RuTabs {
        model: [qsTr("Any"), qsTr("Heard"), qsTr("Never")]
        Binding on currentIndex { value: filters.values.played }
        onCurrentIndexChanged: filters.library.setFilter("played", currentIndex)
        Layout.fillWidth: true
      }

      RuText {
        text: qsTr("Played with")
        kind: "field"
      }
      RuTabs {
        model: [qsTr("Anyone"), qsTr("Solo"), qsTr("Few players")]
        Binding on currentIndex { value: filters.values.company }
        onCurrentIndexChanged: filters.library.setFilter("company", currentIndex)
        Layout.fillWidth: true
      }
      RuStepper {
        visible: filters.values.company === 2
        label: qsTr("Others at most")
        from: 1
        to: 39
        Binding on value { value: filters.values.maxOthers }
        onMoved: filters.library.setFilter("maxOthers", value)
        Layout.fillWidth: true
      }

      RuText {
        text: qsTr("My anime list")
        kind: "field"
      }
      RuTabs {
        model: [qsTr("Any"), qsTr("On it"), qsTr("Not on it")]
        Binding on currentIndex { value: filters.values.list }
        onCurrentIndexChanged: filters.library.setFilter("list", currentIndex)
        Layout.fillWidth: true
      }
      Flow {
        visible: filters.values.list > 0
        spacing: Theme.space4
        Layout.fillWidth: true

        Repeater {
          model: filters.library.statusNames

          delegate: RuCheck {
            required property int index
            required property string modelData

            text: modelData
            Binding on checked { value: filters.values.statuses[index] }
            onToggled: {
              const statuses = filters.values.statuses.slice()
              statuses[index] = checked
              filters.library.setFilter("statuses", statuses)
            }
          }
        }
      }

      RuText {
        text: qsTr("Last 5 solo answers")
        kind: "field"
      }
      RuStepper {
        label: qsTr("At least")
        from: 0
        to: filters.values.maxRate
        step: filters.rateStep
        suffix: "%"
        Binding on value { value: filters.values.minRate }
        onMoved: filters.library.setFilter("minRate", value)
        Layout.fillWidth: true
      }
      RuStepper {
        label: qsTr("At most")
        from: filters.values.minRate
        to: 100
        step: filters.rateStep
        suffix: "%"
        Binding on value { value: filters.values.maxRate }
        onMoved: filters.library.setFilter("maxRate", value)
        Layout.fillWidth: true
      }

      RuText {
        text: qsTr("Sort by")
        kind: "field"
      }
      RuTabs {
        model: [qsTr("Anime"), qsTr("Most played"), qsTr("Worst rate"), qsTr("Last played")]
        Binding on currentIndex { value: filters.values.sort }
        onCurrentIndexChanged: filters.library.setFilter("sort", currentIndex)
        Layout.fillWidth: true
      }
    }

    RowLayout {
      spacing: Theme.space2
      Layout.fillWidth: true

      RuButton {
        visible: filters.library.activeFilterCount > 0
        text: qsTr("Clear filters")
        variant: "ghost"
        onClicked: filters.library.clearFilters()
      }
      RuButton {
        text: qsTr("Apply")
        iconName: "check"
        variant: "primary"
        Layout.fillWidth: true
        onClicked: filters.close()
      }
    }
  }
}
