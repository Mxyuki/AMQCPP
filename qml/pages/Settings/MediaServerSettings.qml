import QtQuick
import QtQuick.Layouts
import Amq

// Which AMQ server the songs come from. A test downloads the same video from each one and keeps the fastest.
RuSurface {
  id: card

  required property MediaServers servers

  readonly property var regions: [qsTr("Europe"), qsTr("North America East"), qsTr("North America West")]

  function timingText(index) {
    const time = servers.timings[index]
    if (time < 0)
      return qsTr("No answer")
    if (time > 0)
      return qsTr("%1 s").arg((time / 1000).toFixed(1))
    return servers.testing ? qsTr("…") : ""
  }

  implicitHeight: body.implicitHeight + 2 * Theme.space5

  ColumnLayout {
    id: body
    anchors.fill: parent
    anchors.margins: Theme.space5
    spacing: Theme.space3

    RowLayout {
      spacing: Theme.space2
      Layout.fillWidth: true

      RuText {
        text: qsTr("Song server")
        kind: "heading"
        Layout.fillWidth: true
      }
      RuButton {
        text: card.servers.testing ? qsTr("Testing…") : qsTr("Test")
        iconName: "refresh"
        enabled: !card.servers.testing
        onClicked: card.servers.test()
      }
    }
    RuTabs {
      model: card.servers.names
      Binding on currentIndex { value: card.servers.current }
      Layout.fillWidth: true
      onCurrentIndexChanged: card.servers.current = currentIndex
    }
    Repeater {
      model: card.servers.names

      delegate: RowLayout {
        required property int index
        required property string modelData

        spacing: Theme.space2
        Layout.fillWidth: true

        RuText {
          text: qsTr("%1 · %2").arg(modelData).arg(card.regions[index])
          kind: index === card.servers.current ? "label" : "meta"
          elide: Text.ElideRight
          maximumLineCount: 1
          Layout.fillWidth: true
        }
        RuText {
          text: card.timingText(index)
          kind: "meta"
        }
      }
    }
  }
}
