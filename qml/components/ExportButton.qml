import QtCore
import QtQuick
import QtQuick.Dialogs
import QtQuick.Layouts
import Amq

// Exports JSON: to a file the person picks, or to the clipboard. exportRequested carries the file, or an empty url
// for the clipboard; the page builds the text and hands it to deliver().
RuButton {
  id: button

  required property AmqController amq
  property string fileName: "amq-export.json"
  property string feedback

  signal exportRequested(url file)

  function deliver(file, json) {
    if (file.toString().length === 0) {
      amq.copyText(json)
      feedback = qsTr("Copied")
    } else {
      feedback = amq.saveText(file, json) ? qsTr("Saved") : qsTr("Not saved")
    }
    feedbackTimer.restart()
  }

  text: feedback.length > 0 ? feedback : qsTr("Export")
  iconName: "download"
  onClicked: menu.toggle()

  Timer {
    id: feedbackTimer
    interval: 2000
    onTriggered: button.feedback = ""
  }

  RuPopup {
    id: menu
    y: button.height + Theme.space2
    x: button.width - width
    padding: Theme.space3

    background: RuSurface {
      radius: Theme.radiusSticker
    }

    contentItem: RuPopupBody {
      spacing: Theme.space2

      RuButton {
        text: qsTr("Save file")
        iconName: "folder"
        variant: "ghost"
        Layout.fillWidth: true
        onClicked: {
          menu.close()
          saveDialog.open()
        }
      }
      RuButton {
        text: qsTr("Copy")
        iconName: "link"
        variant: "ghost"
        Layout.fillWidth: true
        onClicked: {
          menu.close()
          button.exportRequested("")
        }
      }
    }
  }

  FileDialog {
    id: saveDialog
    fileMode: FileDialog.SaveFile
    nameFilters: [qsTr("JSON files (*.json)")]
    defaultSuffix: "json"
    currentFolder: StandardPaths.writableLocation(StandardPaths.DocumentsLocation)
    selectedFile: currentFolder + "/" + button.fileName
    onAccepted: button.exportRequested(selectedFile)
  }
}
