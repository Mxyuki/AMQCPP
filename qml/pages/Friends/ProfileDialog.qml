import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// A player's public profile: avatar, level, stats and badges, straight from the AMQ server.
Popup {
  id: dialog

  required property AmqController amq

  property string playerName

  readonly property var profile: amq.profile.profile
  readonly property bool ready: !amq.profile.loading && amq.profile.error.length === 0 && profile.name !== undefined

  function show(name) {
    playerName = name
    amq.profile.load(name)
    open()
  }

  function statText(stat, suffix) {
    if (stat.hidden)
      return qsTr("Hidden")
    return suffix ? stat.value + suffix : stat.value
  }

  modal: true
  focus: true
  parent: Overlay.overlay
  x: Math.round((parent.width - width) / 2)
  y: Math.round(Theme.safeTop + (parent.height - Theme.safeTop - Theme.safeBottom - height) / 2)
  width: Math.min(440, Overlay.overlay ? Overlay.overlay.width - 2 * Theme.space4 : 440)
  height: Math.min(content.implicitHeight + 2 * Theme.space5, Overlay.overlay ? (Overlay.overlay.height - Theme.safeTop - Theme.safeBottom) - 2 * Theme.space4 : 600)
  padding: 0
  closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

  Overlay.modal: Rectangle { color: Theme.overlay }

  enter: Transition {
    ParallelAnimation {
      NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.durationFast }
      NumberAnimation { property: "scale"; from: 0.9; to: 1; duration: Theme.durationPop; easing.type: Easing.OutBack }
    }
  }

  background: RuSurface {
    radius: Theme.radiusLarge
    shadowSize: Theme.shadowLarge
  }

  contentItem: RuFlickable {
    contentWidth: width
    contentHeight: content.implicitHeight + 2 * Theme.space5

    ColumnLayout {
      id: content
      x: Theme.space5
      y: Theme.space5
      width: parent.width - 2 * Theme.space5
      spacing: Theme.space4

      RowLayout {
        spacing: Theme.space4
        Layout.fillWidth: true

        RuAvatar {
          name: dialog.playerName
          source: dialog.ready ? dialog.profile.avatarUrl : ""
          size: 88
        }
        ColumnLayout {
          spacing: Theme.space1
          Layout.fillWidth: true

          RuText {
            text: dialog.playerName
            kind: "title"
            elide: Text.ElideRight
            maximumLineCount: 1
            Layout.fillWidth: true
          }
          RuChip {
            visible: dialog.ready
            text: qsTr("Level %1").arg(dialog.ready ? dialog.profile.level : 0)
            iconName: "star"
          }
          RuText {
            visible: dialog.ready && dialog.profile.originalName.length > 0
                     && dialog.profile.originalName !== dialog.playerName
            text: qsTr("Used to be %1").arg(dialog.ready ? dialog.profile.originalName : "")
            kind: "meta"
            Layout.fillWidth: true
          }
        }
      }

      RowLayout {
        visible: dialog.amq.profile.loading
        spacing: Theme.space2
        Layout.alignment: Qt.AlignHCenter

        RuKira {
          spinning: dialog.amq.profile.loading
        }
        RuText {
          text: qsTr("Opening the profile…")
          kind: "note"
        }
      }
      RuNotice {
        visible: dialog.amq.profile.error.length > 0
        kind: "danger"
        title: qsTr("Couldn't open the profile")
        text: dialog.amq.profile.error
        Layout.fillWidth: true

        RuButton {
          text: qsTr("Try again")
          onClicked: dialog.amq.profile.load(dialog.playerName)
        }
      }

      GridLayout {
        visible: dialog.ready
        columns: 2
        columnSpacing: Theme.space4
        rowSpacing: Theme.space3
        Layout.fillWidth: true

        ProfileStat {
          label: qsTr("Songs played")
          value: dialog.ready ? dialog.statText(dialog.profile.songCount) : ""
        }
        ProfileStat {
          label: qsTr("Guess rate")
          value: dialog.ready ? dialog.statText(dialog.profile.guessPercent, " %") : ""
        }
        ProfileStat {
          label: qsTr("Member since")
          value: dialog.ready ? dialog.statText(dialog.profile.creationDate) : ""
        }
        ProfileStat {
          label: qsTr("Anime list")
          value: dialog.ready && dialog.profile.listUser.length > 0 ? dialog.profile.listUser : qsTr("None")
        }
      }

      ColumnLayout {
        visible: dialog.ready && dialog.profile.badges.length > 0
        spacing: Theme.space2
        Layout.fillWidth: true

        RuText {
          text: qsTr("Badges")
          kind: "field"
          Layout.fillWidth: true
        }
        Flow {
          spacing: Theme.space2
          Layout.fillWidth: true
          Layout.preferredHeight: childrenRect.height

          Repeater {
            model: dialog.ready ? dialog.profile.badges : []

            delegate: Image {
              required property url modelData

              source: modelData
              sourceSize: Qt.size(96, 96)
              width: 48
              height: 48
              fillMode: Image.PreserveAspectFit
              asynchronous: true
              Accessible.ignored: true
            }
          }
        }
      }

      RuButton {
        text: qsTr("Close")
        variant: "primary"
        Layout.alignment: Qt.AlignRight
        onClicked: dialog.close()
      }
    }
  }
}
