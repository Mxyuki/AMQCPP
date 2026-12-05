import QtQuick
import QtQuick.Layouts
import Amq

// One data field of a socket command: a switch for true/false, a text input for everything else.
ColumnLayout {
  id: input

  required property var field

  readonly property string fieldName: field.name
  readonly property var value: field.kind === "boolean" ? check.checked : textField.text

  function showError(message) {
    textField.error = message
  }

  spacing: 0

  RuField {
    id: textField
    visible: input.field.kind !== "boolean"
    label: input.field.name
    required: input.field.required
    hint: input.hintFor(input.field.kind)
    inputMethodHints: input.field.kind === "number" ? Qt.ImhFormattedNumbersOnly : Qt.ImhNone
    Layout.fillWidth: true
    onTextChanged: error = ""
  }
  RuCheck {
    id: check
    visible: input.field.kind === "boolean"
    text: input.field.name + (input.field.required ? " *" : "")
    Layout.fillWidth: true
  }

  function hintFor(kind) {
    switch (kind) {
    case "number": return qsTr("A number.")
    case "json": return qsTr("JSON: an object or a list.")
    case "auto": return qsTr("A number, true, false or text.")
    default: return ""
    }
  }
}
