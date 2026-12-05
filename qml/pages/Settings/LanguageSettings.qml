import QtQuick
import QtQuick.Layouts
import Amq

// The app's language. Each name is written in its own language, so anyone can find theirs.
RuSurface {
  id: language

  readonly property var codes: ["", "en", "fr", "ja"]

  implicitHeight: body.implicitHeight + 2 * Theme.space5

  ColumnLayout {
    id: body
    anchors.fill: parent
    anchors.margins: Theme.space5
    spacing: Theme.space3

    RuText {
      text: qsTr("Language")
      kind: "heading"
      Layout.fillWidth: true
    }
    RuTabs {
      model: [qsTr("Automatic"), "English", "Français", "日本語"]
      currentIndex: Math.max(0, language.codes.indexOf(AppLanguage.language))
      Layout.fillWidth: true
      onCurrentIndexChanged: AppLanguage.language = language.codes[currentIndex]
    }
  }
}
