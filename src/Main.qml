import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 660; height: 600; minimumWidth: 500; minimumHeight: 500
    visible: true
    title: qsTr("WolfCast – Cynap Bildschirmübertragung")
    color: "#101114"
    Material.theme: Material.Dark
    Material.accent: backend.accent
    property bool helpVisible: false

    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; onActivated: helpVisible = !helpVisible }
    Shortcut { sequence: "Q"; context: Qt.ApplicationShortcut; onActivated: Qt.quit() }
    Shortcut { sequence: "Space"; context: Qt.ApplicationShortcut; onActivated: backend.streaming ? backend.stop() : backend.start(address.text, pin.text, audio.checked, mode.currentIndex === 0) }

    ScrollView {
        anchors.fill: parent
        anchors.margins: 24
        contentWidth: availableWidth
        ColumnLayout {
            width: parent.width
            spacing: 16
            Label { text: qsTr("WolfCast"); font.pixelSize: 30; font.bold: true; color: backend.accent }
            Label {
                Layout.fillWidth: true
                text: qsTr("Bildschirm an einen WolfVision Cynap senden")
                wrapMode: Text.WordWrap
                color: "#b6bac3"
            }
            Rectangle { Layout.fillWidth: true; height: 1; color: "#34363d" }
            ComboBox {
                id: mode
                Layout.fillWidth: true
                model: [qsTr("Chromecast (Cynap Pure Mini)"), qsTr("AirPlay (alternativ)")]
                onCurrentIndexChanged: { backend.stop(); if (pin) pin.clear() }
            }
            Label {
                Layout.fillWidth: true
                text: mode.currentIndex === 0
                      ? qsTr("Chromecast benötigt am Cynap keine PIN. Ein lokaler Dialog zur Bildschirmauswahl erscheint nur, wenn die Freigabe noch nicht gespeichert ist.")
                      : qsTr("AirPlay: aktuelle PIN vom Cynap-Bildschirm eingeben. Der Cynap kann diesen Verbindungsweg trotz angezeigter PIN ablehnen.")
                wrapMode: Text.WordWrap
                color: "#b6bac3"
            }
            RowLayout {
                Layout.fillWidth: true
                Button { text: qsTr("Geräte suchen"); onClicked: backend.scan(mode.currentIndex === 0, address.text, backend.searchNetworks) }
                ToolButton {
                    text: "⚙"
                    font.pixelSize: 20
                    Accessible.name: qsTr("Suchoptionen")
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("Suchoptionen")
                    onClicked: searchSettings.open()
                }
                Label { Layout.fillWidth: true; text: qsTr("Oder die IP vom Cynap-Bildschirm eingeben"); wrapMode: Text.WordWrap; color: "#a5aab4" }
            }
            Repeater {
                model: backend.devices
                delegate: Button {
                    required property var modelData
                    Layout.fillWidth: true
                    text: modelData.name + "  ·  " + modelData.address
                    onClicked: address.text = modelData.address
                }
            }
            TextField {
                id: address
                Layout.fillWidth: true
                placeholderText: qsTr("IP-Adresse oder Hostname des Cynap")
                inputMethodHints: Qt.ImhUrlCharactersOnly
            }
            TextField {
                id: pin
                Layout.fillWidth: true
                visible: mode.currentIndex === 1
                placeholderText: qsTr("Aktuelle PIN vom Bildschirm (falls AirPlay eine verlangt)")
                inputMethodHints: Qt.ImhDigitsOnly | Qt.ImhSensitiveData
                maximumLength: 8
            }
            CheckBox { id: audio; text: qsTr("Systemton übertragen"); checked: false }
            Label {
                Layout.fillWidth: true
                visible: audio.checked
                text: qsTr("Für Systemton muss die lokale Standardausgabe eingeschaltet sein und Lautstärke über 0 haben.")
                wrapMode: Text.WordWrap
                color: "#a5aab4"
            }
            Label {
                Layout.fillWidth: true
                text: qsTr("Die Bildschirmauswahl erfolgt auf diesem Linux-Rechner. Am Cynap erscheint dafür kein Portal.")
                wrapMode: Text.WordWrap
                color: "#a5aab4"
            }
            Button {
                Layout.fillWidth: true
                highlighted: true
                text: backend.streaming ? qsTr("Übertragung stoppen") : qsTr("Bildschirm übertragen")
                onClicked: backend.streaming ? backend.stop() : backend.start(address.text, pin.text, audio.checked, mode.currentIndex === 0)
            }
            Label { Layout.fillWidth: true; text: backend.status; wrapMode: Text.WordWrap }
            Button { text: qsTr("Diagnose anzeigen"); onClicked: diagnostics.visible = !diagnostics.visible }
            ScrollView {
                id: diagnostics
                Layout.fillWidth: true
                Layout.preferredHeight: 130
                visible: false
                TextArea { text: backend.log; readOnly: true; wrapMode: Text.WrapAnywhere; font.family: "monospace"; font.pixelSize: 11 }
            }
            Label {
                visible: helpVisible
                Layout.fillWidth: true
                text: qsTr("Tastatur: Leertaste Start/Stopp · ? Hilfe · Q Beenden")
                wrapMode: Text.WordWrap
            }
        }
    }

    Popup {
        id: searchSettings
        parent: win.contentItem
        x: (win.width - width) / 2
        y: (win.height - height) / 2
        width: Math.min(win.width - 40, 480)
        modal: true
        focus: true
        padding: 20
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        onOpened: {
            networkInput.text = backend.searchNetworks
            settingsError.text = ""
            networkInput.forceActiveFocus()
        }
        ColumnLayout {
            width: parent.width
            spacing: 12
            Label { text: qsTr("Suchoptionen"); font.pixelSize: 20; font.bold: true }
            Label {
                Layout.fillWidth: true
                text: qsTr("Zusätzliche IPv4-Suchnetze (optional)")
                wrapMode: Text.WordWrap
            }
            TextField {
                id: networkInput
                Layout.fillWidth: true
                placeholderText: qsTr("z. B. 192.168.50.0/24")
                onTextChanged: settingsError.text = ""
            }
            Label {
                Layout.fillWidth: true
                text: qsTr("Leer lassen für die automatische Suche. Mehrere Bereiche mit Komma trennen.")
                wrapMode: Text.WordWrap
                color: "#a5aab4"
            }
            Label {
                id: settingsError
                Layout.fillWidth: true
                visible: text.length > 0
                wrapMode: Text.WordWrap
                color: "#ff888c"
            }
            RowLayout {
                Layout.fillWidth: true
                Button { text: qsTr("Leeren"); onClicked: networkInput.clear() }
                Item { Layout.fillWidth: true }
                Button { text: qsTr("Abbrechen"); onClicked: searchSettings.close() }
                Button {
                    text: qsTr("Speichern")
                    highlighted: true
                    onClicked: {
                        if (backend.saveSearchNetworks(networkInput.text)) searchSettings.close()
                        else settingsError.text = backend.status
                    }
                }
            }
        }
    }
}
