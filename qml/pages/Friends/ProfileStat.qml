import QtQuick
import QtQuick.Layouts
import Amq

// A labelled figure on the profile card; with a url, the figure is a link that opens in the browser.
ColumnLayout {
  id: stat

  property string label
  property string value
  property string url

  spacing: 0
  Layout.fillWidth: true
  Layout.preferredWidth: 1

  RuText {
    text: stat.label
    kind: "field"
    Layout.fillWidth: true
  }
  RuText {
    text: stat.value
    kind: "heading"
    color: stat.url.length > 0 ? Theme.focus : Theme.textMain
    font.underline: stat.url.length > 0
    elide: Text.ElideRight
    maximumLineCount: 1
    Layout.fillWidth: true

    TapHandler {
      enabled: stat.url.length > 0
      cursorShape: Qt.PointingHandCursor
      onTapped: Qt.openUrlExternally(stat.url)
    }
  }
}
