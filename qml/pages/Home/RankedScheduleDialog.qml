import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// The week of the Quiz of the Day: ranked, themed (with its quiz), championship and rest days, one row a day.
Popup {
  id: dialog

  required property AmqController amq

  readonly property var ranked: amq.ranked

  function show() {
    ranked.showCurrentWeek()
    open()
  }

  modal: true
  focus: true
  parent: Overlay.overlay
  x: Math.round((parent.width - width) / 2)
  y: Math.round(Theme.safeTop + (parent.height - Theme.safeTop - Theme.safeBottom - height) / 2)
  width: Math.min(480, Overlay.overlay ? Overlay.overlay.width - 2 * Theme.space3 : 480)
  height: Math.min(implicitHeight, Overlay.overlay ? Overlay.overlay.height - Theme.safeTop - Theme.safeBottom
                                                     - 2 * Theme.space3 : implicitHeight)
  padding: Theme.space4
  closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

  Overlay.modal: Rectangle { color: Theme.overlay }

  background: RuSurface {
    radius: Theme.radiusLarge
    shadowSize: Theme.shadowLarge
  }

  contentItem: ColumnLayout {
    spacing: Theme.space3

    RuText {
      text: qsTr("Schedule")
      kind: "title"
      Layout.fillWidth: true
    }

    RowLayout {
      spacing: Theme.space2
      Layout.fillWidth: true

      RuButton {
        iconName: "chevron-left"
        iconOnly: true
        accessibleName: qsTr("Previous week")
        enabled: dialog.ranked.canGoBack
        onClicked: dialog.ranked.showPreviousWeek()
      }
      RuText {
        text: dialog.ranked.weekLabel
        kind: "heading"
        horizontalAlignment: Text.AlignHCenter
        elide: Text.ElideRight
        maximumLineCount: 1
        Layout.fillWidth: true
      }
      RuButton {
        iconName: "chevron-right"
        iconOnly: true
        accessibleName: qsTr("Next week")
        onClicked: dialog.ranked.showNextWeek()
      }
    }

    RuKira {
      visible: dialog.ranked.scheduleLoading
      spinning: visible
      size: 20
      Layout.alignment: Qt.AlignHCenter
    }

    RuPopupBody {
      spacing: Theme.space2
      Layout.fillWidth: true
      Layout.fillHeight: true

      Repeater {
        model: dialog.ranked.days

        delegate: RankedDayRow {
          required property var modelData
          weekday: modelData.weekday
          date: modelData.date
          type: modelData.type
          title: modelData.title
          note: modelData.note
          today: modelData.today
          past: modelData.past
          Layout.fillWidth: true
        }
      }
    }
  }
}
