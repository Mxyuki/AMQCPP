import QtQuick
import QtQuick.Layouts
import Amq

// A labelled figure on the profile card.
ColumnLayout {
  property string label
  property string value

  spacing: 0
  Layout.fillWidth: true
  Layout.preferredWidth: 1

  RuText {
    text: parent.label
    kind: "field"
    Layout.fillWidth: true
  }
  RuText {
    text: parent.value
    kind: "heading"
    elide: Text.ElideRight
    maximumLineCount: 1
    Layout.fillWidth: true
  }
}
