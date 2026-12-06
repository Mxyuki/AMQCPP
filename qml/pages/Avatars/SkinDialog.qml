import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// One skin up close: wear it, keep it in favorites, or aim the resonance system at it.
Popup {
  id: dialog

  required property AmqController amq

  readonly property var avatars: amq.avatars
  property int avatarId: 0
  property int colorId: 0
  property var skin: ({})
  readonly property bool ready: skin.avatarId !== undefined

  function show(avatarId, colorId) {
    dialog.avatarId = avatarId
    dialog.colorId = colorId
    refresh()
    open()
  }

  function refresh() {
    skin = avatars.skin(avatarId, colorId)
  }

  modal: true
  focus: true
  parent: Overlay.overlay
  x: Math.round((parent.width - width) / 2)
  y: Math.round(Theme.safeTop + (parent.height - Theme.safeTop - Theme.safeBottom - height) / 2)
  width: Math.min(420, Overlay.overlay ? Overlay.overlay.width - 2 * Theme.space4 : 420)
  readonly property real heightLimit: Overlay.overlay
      ? Overlay.overlay.height - Theme.safeTop - Theme.safeBottom - 2 * Theme.space4 : 640
  height: Math.min(content.implicitHeight + 2 * Theme.space5, heightLimit)
  padding: 0
  closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

  Overlay.modal: Rectangle { color: Theme.overlay }

  enter: Transition {
    ParallelAnimation {
      NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.durationFast }
      NumberAnimation {
        property: "scale"; from: 0.9; to: 1; duration: Theme.durationPop; easing.type: Easing.OutBack
      }
    }
  }

  background: RuSurface {
    radius: Theme.radiusLarge
    shadowSize: Theme.shadowLarge
  }

  Connections {
    target: dialog.avatars
    enabled: dialog.opened
    function onCatalogChanged() { dialog.refresh() }
    function onAvatarChanged() { dialog.refresh() }
    function onResonanceChanged() { dialog.refresh() }
  }

  contentItem: RuFlickable {
    contentWidth: width
    contentHeight: content.implicitHeight + 2 * Theme.space5

    ColumnLayout {
      id: content
      x: Theme.space5
      y: Theme.space5
      width: parent.width - 2 * Theme.space5
      spacing: Theme.space3

      Rectangle {
        Layout.fillWidth: true
        implicitHeight: Math.min(340, width * 1.1)
        radius: Theme.radiusSmall
        color: Theme.sunken
        border.width: Theme.outline
        border.color: dialog.ready && dialog.skin.tier > 0 ? Theme.tierColor(dialog.skin.tier) : Theme.ink
        clip: true

        Image {
          anchors.fill: parent
          anchors.margins: Theme.outline
          source: dialog.ready ? dialog.skin.background : ""
          sourceSize.width: width * 2
          fillMode: Image.PreserveAspectCrop
          asynchronous: true
        }
        AvatarFigure {
          anchors.fill: parent
          anchors.margins: Theme.outline
          source: dialog.ready ? dialog.skin.picture : ""
          sizeModifier: dialog.ready ? dialog.skin.sizeModifier : 0
        }
        RuPicture {
          visible: dialog.ready && dialog.skin.tier > 0
          x: Theme.space2
          y: Theme.space2
          source: dialog.ready ? Cdn.ticket(Math.max(1, dialog.skin.tier), 100) : ""
          size: 44
        }
      }

      ColumnLayout {
        spacing: 2
        Layout.fillWidth: true

        RuText {
          text: dialog.ready ? dialog.skin.title : ""
          kind: "heading"
          Layout.fillWidth: true
        }
        RuText {
          text: dialog.ready ? dialog.skin.colorName : ""
          kind: "meta"
          Layout.fillWidth: true
        }
      }

      Flow {
        spacing: Theme.space2
        Layout.fillWidth: true

        RuChip {
          visible: dialog.ready && dialog.skin.tier > 0
          text: dialog.ready ? dialog.skin.tierName : ""
          color: dialog.ready ? Theme.tierColor(dialog.skin.tier) : Theme.blond
        }
        RuChip {
          visible: dialog.ready && dialog.skin.worn
          text: qsTr("Worn")
          iconName: "check"
          color: Theme.scoopMint
        }
        RuChip {
          visible: dialog.ready && dialog.skin.isTarget
          text: qsTr("Resonance target")
          iconName: "star"
          color: Theme.scoopStrawberry
        }
        RuChip {
          visible: dialog.ready && !dialog.skin.owned && dialog.skin.notePrice > 0
          text: dialog.ready ? qsTr("%1 notes").arg(dialog.skin.notePrice.toLocaleString(Qt.locale(), "f", 0)) : ""
          color: Theme.paper
        }
        RuChip {
          visible: dialog.ready && dialog.skin.world.length > 0
          text: dialog.ready ? dialog.skin.world : ""
          color: Theme.paper
        }
      }

      RowLayout {
        spacing: Theme.space2
        Layout.fillWidth: true

        RuButton {
          visible: dialog.ready && dialog.skin.owned
          text: dialog.ready && dialog.skin.worn ? qsTr("Worn") : qsTr("Wear")
          iconName: "user"
          variant: "primary"
          enabled: dialog.ready && !dialog.skin.worn
          Layout.fillWidth: true
          onClicked: dialog.avatars.wear(dialog.avatarId, dialog.colorId)
        }
        RuButton {
          visible: dialog.ready && dialog.skin.owned
          text: dialog.ready && dialog.skin.favorite ? qsTr("Unfavorite") : qsTr("Favorite")
          iconName: "heart"
          Layout.fillWidth: true
          onClicked: dialog.avatars.toggleFavorite(dialog.avatarId, dialog.colorId)
        }
        RuButton {
          visible: dialog.ready && dialog.skin.canTarget && !dialog.skin.isTarget
          text: qsTr("Set as target")
          iconName: "star"
          variant: "primary"
          Layout.fillWidth: true
          onClicked: targetConfirm.toggle()

          RuConfirm {
            id: targetConfirm
            y: -height - Theme.space2
            text: dialog.avatars.resonance.hasTarget ? qsTr("Swapping costs half your points.")
                                                     : qsTr("Every roll counts toward it.")
            confirmText: qsTr("Set target")
            onConfirmed: dialog.avatars.setResonanceTarget(dialog.avatarId, dialog.colorId)
          }
        }
      }
      RuText {
        visible: dialog.ready && !dialog.skin.owned && !dialog.skin.canTarget
        text: qsTr("Not owned.")
        kind: "note"
        Layout.fillWidth: true
      }
    }
  }
}
