import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// Every event received from the server and every command sent. Tap a row to read the whole payload.
RuSurface {
  id: log

  required property AmqController amq

  ColumnLayout {
    anchors.fill: parent
    anchors.margins: Theme.space5
    spacing: Theme.space3

    RowLayout {
      Layout.fillWidth: true

      RuText {
        text: qsTr("Event log")
        kind: "title"
        Layout.fillWidth: true
      }
      RuButton {
        text: qsTr("Clear log")
        visible: list.count > 0
        onClicked: log.amq.clearLog()
      }
    }

    ListView {
      id: list
      clip: true
      model: log.amq.log
      Layout.fillWidth: true
      Layout.fillHeight: true
      ScrollBar.vertical: ScrollBar {}
      onCountChanged: if (atYEnd || count < 2) Qt.callLater(positionViewAtEnd)

      delegate: Item {
        id: row

        required property string time
        required property string name
        required property string payload

        property bool expanded: false

        width: ListView.view.width - Theme.space3
        implicitHeight: text.implicitHeight + 2 * Theme.space2
        height: implicitHeight
        Accessible.role: Accessible.ListItem
        Accessible.name: name

        ColumnLayout {
          id: text
          anchors.fill: parent
          anchors.topMargin: Theme.space2
          anchors.bottomMargin: Theme.space2
          spacing: 2

          RowLayout {
            spacing: Theme.space2
            Layout.fillWidth: true

            RuText {
              text: row.time
              kind: "mono"
              wrapMode: Text.NoWrap
            }
            RuText {
              text: row.name
              kind: "label"
              elide: Text.ElideRight
              maximumLineCount: 1
              Layout.fillWidth: true
            }
          }
          RuText {
            text: row.payload
            kind: "mono"
            elide: row.expanded ? Text.ElideNone : Text.ElideRight
            maximumLineCount: row.expanded ? 1000 : 2
            wrapMode: Text.WrapAnywhere
            Layout.fillWidth: true
          }
        }
        Rectangle {
          anchors.bottom: parent.bottom
          width: parent.width
          height: 1
          color: Theme.line
        }
        TapHandler {
          onTapped: row.expanded = !row.expanded
        }
      }

      ColumnLayout {
        anchors.centerIn: parent
        visible: list.count === 0
        spacing: Theme.space2

        RuText {
          text: qsTr("Nothing yet")
          kind: "heading"
          Layout.alignment: Qt.AlignHCenter
        }
        RuText {
          text: qsTr("No events yet.")
          kind: "note"
          horizontalAlignment: Text.AlignHCenter
          Layout.maximumWidth: 280
        }
      }
    }
  }
}
