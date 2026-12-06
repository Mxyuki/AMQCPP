import QtQuick
import QtQuick.Layouts
import Amq

// Account, game options and the developer tools, one tab each.
Item {
  id: page

  required property AmqController amq

  readonly property bool compact: width < Theme.compactWidth
  readonly property int gutter: compact ? Theme.space4 : Theme.space6
  readonly property int accountTab: 0
  readonly property int gameTab: 1
  readonly property int developerTab: 2
  readonly property int maxAccountWidth: 560

  property alias tabIndex: tabs.currentIndex

  ColumnLayout {
    anchors.fill: parent
    anchors.margins: page.gutter
    spacing: Theme.space4

    RuPageHeader {
      title: qsTr("Settings")
      note: {
        switch (tabs.currentIndex) {
        case page.developerTab: return qsTr("Raw server commands.")
        case page.gameTab: return qsTr("Saved on your account.")
        default: return qsTr("This device.")
        }
      }
      Layout.fillWidth: true
    }
    RuTabs {
      id: tabs
      model: [qsTr("Account"), qsTr("Game"), qsTr("Developer")]
      Layout.fillWidth: true
    }

    StackLayout {
      currentIndex: tabs.currentIndex
      Layout.fillWidth: true
      Layout.fillHeight: true

      RuFlickable {
        contentWidth: width
        contentHeight: deviceSettings.implicitHeight + Theme.shadow

        ColumnLayout {
          id: deviceSettings
          width: Math.min(parent.width - Theme.shadow, page.maxAccountWidth)
          spacing: Theme.space4

          AccountSettings {
            amq: page.amq
            Layout.fillWidth: true
          }
          LanguageSettings {
            Layout.fillWidth: true
          }
          MediaServerSettings {
            servers: page.amq.mediaServers
            Layout.fillWidth: true
          }
        }
      }
      RuFlickable {
        contentWidth: width
        contentHeight: gameSettings.implicitHeight + Theme.shadow

        GameSettings {
          id: gameSettings
          amq: page.amq
          width: Math.min(parent.width - Theme.shadow, page.maxAccountWidth)
        }
      }
      DeveloperPage {
        amq: page.amq
      }
    }
  }
}
