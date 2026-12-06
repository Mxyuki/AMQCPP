import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// Every song AMQ can play, with the player's record on the ones they heard. Search and filter, open a song to hear
// it, export what is listed. The list comes from AMQ and is refreshed when the page opens.
Item {
  id: page

  required property AmqController amq

  readonly property var library: amq.library
  readonly property bool compact: width < Theme.compactWidth
  readonly property int gutter: compact ? Theme.space3 : Theme.space6
  readonly property int maxContentWidth: 900
  readonly property bool filtered: library.filter.text.length > 0 || library.activeFilterCount > 0
  property url pendingExport

  onVisibleChanged: {
    if (visible)
      library.open()
  }

  Connections {
    target: page.library

    function onExportReady(json) {
      exportButton.deliver(page.pendingExport, json)
    }
  }

  SongDialog {
    id: songDialog
    amq: page.amq
  }

  ColumnLayout {
    anchors.fill: parent
    anchors.margins: page.gutter
    anchors.bottomMargin: 0
    spacing: Theme.space3

    RuPageHeader {
      visible: !page.compact
      title: qsTr("Library")
      note: qsTr("%n song(s) listed.", "", page.library.resultCount)
      Layout.fillWidth: true
      Layout.maximumWidth: page.maxContentWidth
    }

    RowLayout {
      spacing: Theme.space2
      Layout.fillWidth: true
      Layout.maximumWidth: page.maxContentWidth

      RuField {
        label: qsTr("Search songs")
        labelVisible: false
        leadingIcon: "search"
        placeholderText: qsTr("Anime, song, artist")
        Layout.fillWidth: true
        onDisplayTextChanged: page.library.setFilter("text", displayText)
      }
      RuButton {
        text: page.library.activeFilterCount > 0 ? qsTr("Filters · %1").arg(page.library.activeFilterCount)
                                                 : qsTr("Filters")
        iconName: "rows"
        iconOnly: page.compact && page.library.activeFilterCount === 0
        accessibleName: qsTr("Filters")
        variant: page.library.activeFilterCount > 0 ? "secondary" : "default"
        onClicked: filters.toggle()

        LibraryFilters {
          id: filters
          library: page.library
          y: parent.height + Theme.space2
          x: parent.width - width
        }
      }
      ExportButton {
        id: exportButton
        amq: page.amq
        iconOnly: page.compact && feedback.length === 0
        accessibleName: qsTr("Export")
        enabled: page.library.resultCount > 0 && !page.library.exporting
        busy: page.library.exporting
        fileName: "amq-songs.json"
        onExportRequested: file => {
          page.pendingExport = file
          page.library.exportResults()
        }
      }
      AddToDeckButton {
        amq: page.amq
        iconOnly: page.compact && feedback.length === 0
        enabled: page.library.resultCount > 0
      }
    }

    RowLayout {
      visible: page.library.loading || page.library.exporting
      spacing: Theme.space2
      Layout.fillWidth: true

      RuKira {
        spinning: parent.visible
        size: 16
      }
      RuText {
        text: page.library.exporting ? qsTr("Getting links %1/%2…").arg(page.library.exportDone)
                                                                     .arg(page.library.exportTotal)
                                     : qsTr("Updating the song list…")
        kind: "note"
        Layout.fillWidth: true
      }
      RuButton {
        visible: page.library.exporting
        text: qsTr("Cancel")
        variant: "ghost"
        onClicked: page.library.cancelExport()
      }
    }

    RuNotice {
      visible: page.library.error.length > 0
      kind: "danger"
      title: qsTr("Song list")
      text: page.library.error
      Layout.fillWidth: true
      Layout.maximumWidth: page.maxContentWidth
    }

    Item {
      Layout.fillWidth: true
      Layout.fillHeight: true
      Layout.maximumWidth: page.maxContentWidth

      ListView {
        id: list
        anchors.fill: parent
        clip: true
        model: page.library.results
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}

        delegate: LibrarySongRow {
          required property int annSongId

          width: list.width - (list.ScrollBar.vertical.visible ? list.ScrollBar.vertical.width : 0)
          onClicked: songDialog.show(annSongId)
        }
      }

      ColumnLayout {
        anchors.centerIn: parent
        visible: page.library.resultCount === 0 && !page.library.loading
        spacing: Theme.space3
        width: Math.min(parent.width, 320)

        RuText {
          text: page.filtered ? qsTr("No song matches") : qsTr("No songs yet")
          kind: "heading"
          Layout.alignment: Qt.AlignHCenter
        }
        RuText {
          text: page.filtered ? qsTr("Loosen the filters.") : qsTr("Play a game to start.")
          kind: "note"
          horizontalAlignment: Text.AlignHCenter
          Layout.fillWidth: true
        }
        RuButton {
          visible: page.library.activeFilterCount > 0
          text: qsTr("Clear filters")
          Layout.alignment: Qt.AlignHCenter
          onClicked: page.library.clearFilters()
        }
      }
    }
  }
}
