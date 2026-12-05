import QtQuick
import QtQuick.Layouts
import Amq

// The fields of the chosen command, built from the catalog. Required ones carry a star.
ColumnLayout {
  id: form

  property var command: null

  readonly property var fields: command ? command.fields : []
  readonly property bool hasRequired: fields.some(field => field.required)

  function values() {
    const result = {}
    for (let i = 0; i < repeater.count; ++i) {
      const input = repeater.itemAt(i)
      result[input.fieldName] = input.value
    }
    return result
  }

  function showErrors(errors) {
    let firstFailing = null
    for (let i = 0; i < repeater.count; ++i) {
      const input = repeater.itemAt(i)
      if (input.fieldName in errors) {
        input.showError(errors[input.fieldName])
        firstFailing = firstFailing ?? input
      }
    }
    if (firstFailing)
      firstFailing.forceActiveFocus()
  }

  spacing: Theme.space3

  RuText {
    visible: form.command !== null && form.fields.length === 0
    kind: "note"
    text: qsTr("No fields.")
    Layout.fillWidth: true
  }
  RuText {
    visible: form.hasRequired
    kind: "meta"
    text: qsTr("* required")
    Layout.fillWidth: true
  }

  Repeater {
    id: repeater
    model: form.fields

    delegate: CommandFieldInput {
      required property var modelData

      field: modelData
      Layout.fillWidth: true
    }
  }
}
