import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// Fills a deck from the library: search and filter as on the library page, then add every song listed. The search
// and filters are the library's own, so the page shows the same selection afterwards.
Popup {
  id: dialog

  required property AmqController amq
  property string deckId

  readonly property var library: amq.library
  // The whole library is never added at once: a search or a filter comes first.
  readonly property bool filtered: library.filter.text.length > 0 || library.activeFilterCount > 0

  signal added(int count)

  function show(id) {
    deckId = id
    library.open()
    open()
  }

  modal: true
  focus: true
  parent: Overlay.overlay
  x: Math.round((parent.width - width) / 2)
  y: Math.round(Theme.safeTop + (parent.height - Theme.safeTop - Theme.safeBottom - height) / 2)
  width: Math.min(560, Overlay.overlay ? Overlay.overlay.width - 2 * Theme.space3 : 560)
  height: Overlay.overlay ? (Overlay.overlay.height - Theme.safeTop - Theme.safeBottom) - 2 * Theme.space3 : 640
  padding: 0
  closePolicy: Popup.CloseOnEscape

  Overlay.modal: Rectangle { color: Theme.overlay }

  background: RuSurface {
    radius: Theme.radiusLarge
    shadowSize: Theme.shadowLarge
  }

  contentItem: ColumnLayout {
    spacing: Theme.space3

    RuText {
      text: qsTr("Songs from the library")
      kind: "title"
      elide: Text.ElideRight
      maximumLineCount: 1
      Layout.fillWidth: true
      Layout.margins: Theme.space4
      Layout.bottomMargin: 0
    }

    RowLayout {
      spacing: Theme.space2
      Layout.fillWidth: true
      Layout.leftMargin: Theme.space4
      Layout.rightMargin: Theme.space4

      RuField {
        label: qsTr("Search songs")
        labelVisible: false
        leadingIcon: "search"
        placeholderText: qsTr("Anime, song, artist")
        text: dialog.library.filter.text
        Layout.fillWidth: true
        onDisplayTextChanged: dialog.library.setFilter("text", displayText)
      }
      RuButton {
        text: dialog.library.activeFilterCount > 0 ? qsTr("Filters · %1").arg(dialog.library.activeFilterCount)
                                                   : qsTr("Filters")
        iconName: "rows"
        variant: dialog.library.activeFilterCount > 0 ? "secondary" : "default"
        onClicked: filters.toggle()

        LibraryFilters {
          id: filters
          library: dialog.library
          y: parent.height + Theme.space2
          x: parent.width - width
        }
      }
    }

    RowLayout {
      visible: dialog.library.loading
      spacing: Theme.space2
      Layout.leftMargin: Theme.space4

      RuKira {
        spinning: parent.visible
        size: 16
      }
      RuText {
        text: qsTr("Updating the song list…")
        kind: "note"
      }
    }

    ListView {
      id: list
      clip: true
      model: dialog.library.results
      boundsBehavior: Flickable.StopAtBounds
      Layout.fillWidth: true
      Layout.fillHeight: true
      Layout.leftMargin: Theme.space4
      Layout.rightMargin: Theme.space3
      ScrollBar.vertical: ScrollBar {}

      delegate: LibrarySongRow {
        width: list.width - (list.ScrollBar.vertical.visible ? list.ScrollBar.vertical.width : 0)
      }

      RuText {
        anchors.centerIn: parent
        visible: list.count === 0 && !dialog.library.loading
        text: qsTr("No song matches")
        kind: "note"
      }
    }

    Rectangle {
      height: Theme.outline
      color: Theme.ink
      Layout.fillWidth: true
    }
    RowLayout {
      spacing: Theme.space2
      Layout.fillWidth: true
      Layout.margins: Theme.space3
      Layout.topMargin: 0

      RuButton {
        text: qsTr("Cancel")
        variant: "ghost"
        onClicked: dialog.close()
      }
      Item {
        Layout.fillWidth: true
      }
      RuButton {
        text: qsTr("Add %n song(s)", "", dialog.library.resultCount)
        iconName: "plus"
        variant: "primary"
        enabled: dialog.filtered && dialog.library.resultCount > 0 && !dialog.library.loading
        onClicked: {
          dialog.added(dialog.amq.training.addLibraryResults(dialog.deckId))
          dialog.close()
        }
      }
    }
  }
}
