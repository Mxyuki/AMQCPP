import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// A labelled text input. The label is always visible; the error replaces the hint.
ColumnLayout {
  id: field

  property string label
  property string hint
  property string error
  property string placeholderText
  property bool required: false
  property bool labelVisible: true
  property string leadingIcon
  property bool revealable: false
  property alias text: input.text
  // Includes the word the keyboard is still composing, which text only gets once the word is done.
  readonly property alias displayText: input.displayText
  property alias echoMode: input.echoMode
  property alias maximumLength: input.maximumLength
  property alias inputItem: input
  property alias inputMethodHints: input.inputMethodHints
  readonly property bool hasError: error.length > 0
  readonly property int keyboardCheckMs: 350

  signal accepted

  function focusInput() {
    input.forceActiveFocus()
  }

  spacing: Theme.space1

  RuText {
    visible: field.labelVisible
    kind: "field"
    text: field.label + (field.required ? " *" : "")
    Layout.fillWidth: true
  }

  RuSurface {
    Layout.fillWidth: true
    implicitHeight: Theme.hitTarget + 4
    radius: Theme.radiusSmall
    outlineWidth: Theme.outlineThin
    outlineColor: field.hasError ? Theme.danger : Theme.ink
    shadowColor: field.hasError ? Theme.danger : Theme.focus
    shadowSize: field.hasError || input.activeFocus ? Theme.shadow : 0
    fill: input.enabled ? Theme.paper : Theme.sunken

    RowLayout {
      anchors.fill: parent
      anchors.leftMargin: 14
      anchors.rightMargin: Theme.space2
      spacing: Theme.space2

      RuIcon {
        visible: field.leadingIcon.length > 0
        name: field.leadingIcon
        color: Theme.textSoft
      }
      TextField {
        id: input
        Layout.fillWidth: true
        Layout.fillHeight: true
        leftPadding: 0
        rightPadding: 0
        background: null
        color: Theme.textMain
        placeholderTextColor: Theme.textFaint
        placeholderText: field.placeholderText
        selectionColor: Theme.blond
        selectedTextColor: Theme.ink
        font.family: Theme.fontText
        font.pixelSize: Theme.sizeMd
        font.weight: Font.DemiBold
        verticalAlignment: TextInput.AlignVCenter
        Accessible.name: field.label
        Accessible.description: field.hasError ? field.error : field.hint
        onAccepted: field.accepted()
        onActiveFocusChanged: {
          if (activeFocus && Theme.touch)
            keyboardCheck.restart()
        }

        // Some phones ignore the first request for the keyboard: ask once more if it has not appeared.
        Timer {
          id: keyboardCheck
          interval: field.keyboardCheckMs
          onTriggered: {
            if (input.activeFocus && SystemInsets.keyboard <= 0)
              SystemInsets.showKeyboard()
          }
        }
      }
      RuButton {
        visible: field.revealable
        variant: "ghost"
        text: input.echoMode === TextInput.Password ? qsTr("Show") : qsTr("Hide")
        implicitHeight: Theme.hitTarget - 8
        focusPolicy: Qt.NoFocus
        onClicked: input.echoMode = input.echoMode === TextInput.Password ? TextInput.Normal : TextInput.Password
      }
    }
  }

  RowLayout {
    visible: field.hasError || field.hint.length > 0
    spacing: Theme.space1
    Layout.fillWidth: true

    RuIcon {
      visible: field.hasError
      name: "alert"
      size: 14
      color: Theme.danger
    }
    RuText {
      text: field.hasError ? field.error : field.hint
      kind: "meta"
      color: field.hasError ? Theme.danger : Theme.textFaint
      font.weight: field.hasError ? Font.ExtraBold : Font.DemiBold
      Layout.fillWidth: true
    }
  }
}
