import QtQuick
import QtQuick.Layouts
import Amq

// The anime lists the game reads: one account per site, and which watch statuses count. With every status off, the
// list stays linked but no longer feeds the game.
RuSurface {
  id: card

  required property UserSettingsController settings

  implicitHeight: body.implicitHeight + 2 * Theme.space5

  ColumnLayout {
    id: body
    anchors.fill: parent
    anchors.margins: Theme.space5
    spacing: Theme.space3

    RuText {
      text: qsTr("Anime list")
      kind: "heading"
      Layout.fillWidth: true
    }
    RuText {
      text: qsTr("Empty name unlinks.")
      kind: "meta"
      Layout.fillWidth: true
    }

    Repeater {
      model: card.settings.lists

      delegate: ColumnLayout {
        id: site

        required property var modelData

        spacing: Theme.space1
        Layout.fillWidth: true

        RowLayout {
          spacing: Theme.space2
          Layout.fillWidth: true

          RuField {
            id: nameField
            label: site.modelData.name
            placeholderText: qsTr("Username")
            text: site.modelData.username
            Layout.fillWidth: true
            onAccepted: card.settings.updateList(site.modelData.site, text)
          }
          RuButton {
            text: qsTr("Update")
            iconName: "refresh"
            busy: card.settings.updatingSite === site.modelData.site
            enabled: card.settings.updatingSite < 0
            Layout.alignment: Qt.AlignBottom
            onClicked: card.settings.updateList(site.modelData.site, nameField.text)
          }
        }
        RuText {
          visible: site.modelData.lastUpdate.length > 0
          text: qsTr("Last updated %1").arg(site.modelData.lastUpdate)
          kind: "meta"
          Layout.fillWidth: true
        }
      }
    }

    RuNotice {
      visible: card.settings.listMessage.length > 0
      kind: card.settings.listMessageIsError ? "danger" : "success"
      title: card.settings.listMessage
      Layout.fillWidth: true
    }

    RuText {
      text: qsTr("Statuses used")
      kind: "field"
      Layout.topMargin: Theme.space2
      Layout.fillWidth: true
    }
    Flow {
      spacing: Theme.space4
      Layout.fillWidth: true

      Repeater {
        model: card.settings.statuses

        delegate: RuCheck {
          required property var modelData

          text: modelData.name
          checked: modelData.on
          onToggled: card.settings.setStatus(modelData.status, checked)
        }
      }
    }
    RuText {
      text: qsTr("None: list off.")
      kind: "meta"
      Layout.fillWidth: true
    }
  }
}
