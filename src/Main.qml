import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 660; height: 600; minimumWidth: 500; minimumHeight: 500
    visible: true
    title: qsTr("WolfCast – Bildschirmübertragung")
    color: "#101114"
    Material.theme: Material.Dark
    Material.accent: backend.accent
    property bool helpVisible: false
    function toggleTransfer() {
        if (backend.streaming) backend.stop()
        else if (extend.checked) backend.startExtended(address.text, pin.text, audio.checked, mode.currentIndex === 0)
        else backend.start(address.text, pin.text, audio.checked, mode.currentIndex === 0)
    }

    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; onActivated: helpVisible = !helpVisible }
    Shortcut { sequence: "Q"; enabled: !pin.activeFocus && !searchSettings.opened && !extendSettings.opened; context: Qt.ApplicationShortcut; onActivated: Qt.quit() }
    Shortcut { sequence: "Space"; enabled: !pin.activeFocus && !searchSettings.opened && !extendSettings.opened; context: Qt.ApplicationShortcut; onActivated: win.toggleTransfer() }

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
                text: qsTr("Bildschirm über Chromecast oder AirPlay übertragen")
                wrapMode: Text.WordWrap
                color: "#b6bac3"
            }
            Rectangle { Layout.fillWidth: true; height: 1; color: "#34363d" }
            ComboBox {
                id: mode
                Layout.fillWidth: true
                model: [qsTr("Chromecast"), qsTr("AirPlay")]
                enabled: !backend.streaming
                onCurrentIndexChanged: { if (pin) pin.clear() }
            }
            Label {
                Layout.fillWidth: true
                text: mode.currentIndex === 0
                      ? qsTr("Bildschirm und optional Systemton an einen Google-Cast-Empfänger übertragen.")
                      : qsTr("Bildschirm und optional Systemton an einen AirPlay-Empfänger übertragen. Wenn der Empfänger einen Code verlangt, kannst du ihn während des Verbindungsaufbaus eingeben.")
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
                Label { Layout.fillWidth: true; text: qsTr("Oder die Empfängeradresse eingeben"); wrapMode: Text.WordWrap; color: "#a5aab4" }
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
                placeholderText: qsTr("IP-Adresse oder Hostname des Empfängers")
                inputMethodHints: Qt.ImhUrlCharactersOnly
            }
            TextField {
                id: pin
                Layout.fillWidth: true
                visible: mode.currentIndex === 1
                placeholderText: backend.awaitingAirPlayCode
                    ? qsTr("Code oder Passwort des Empfängers")
                    : qsTr("AirPlay-PIN (optional, falls bereits angezeigt)")
                echoMode: TextInput.Password
                inputMethodHints: Qt.ImhSensitiveData
                onAccepted: {
                    if (backend.awaitingAirPlayCode && text.length > 0) {
                        backend.submitAirPlayCode(text)
                        clear()
                    }
                }
            }
            Button {
                Layout.fillWidth: true
                visible: backend.awaitingAirPlayCode
                enabled: pin.text.length > 0
                text: qsTr("AirPlay-Code senden")
                onClicked: {
                    backend.submitAirPlayCode(pin.text)
                    pin.clear()
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0
                RowLayout {
                    CheckBox {
                        id: extend
                        enabled: backend.canExtend() && !backend.streaming
                        text: qsTr("Desktop erweitern (experimentell)")
                    }
                    ToolButton {
                        text: "⚙"
                        font.pixelSize: 20
                        enabled: backend.canExtend() && !backend.streaming
                        Accessible.name: qsTr("Einstellungen für Desktop-Erweiterung")
                        ToolTip.visible: hovered
                        ToolTip.text: Accessible.name
                        onClicked: extendSettings.open()
                    }
                }
                CheckBox { id: audio; text: qsTr("Systemton übertragen"); checked: false }
            }
            Label {
                Layout.fillWidth: true
                visible: audio.checked
                text: qsTr("Für Systemton muss die lokale Standardausgabe eingeschaltet sein und Lautstärke über 0 haben.")
                wrapMode: Text.WordWrap
                color: "#a5aab4"
            }
            Button {
                Layout.fillWidth: true
                highlighted: true
                text: backend.streaming ? qsTr("Übertragung stoppen") : qsTr("Bildschirm übertragen")
                onClicked: win.toggleTransfer()
            }
            Label { Layout.fillWidth: true; text: backend.status; wrapMode: Text.WordWrap }
            Button { text: diagnostics.visible ? qsTr("Diagnose ausblenden") : qsTr("Diagnose anzeigen"); onClicked: diagnostics.visible = !diagnostics.visible }
            ScrollView {
                id: diagnostics
                Layout.fillWidth: true
                Layout.preferredHeight: Math.max(300, win.height * 0.5)
                visible: false
                contentWidth: availableWidth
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

    Dialog {
        id: extendSettings
        parent: win.contentItem
        anchors.centerIn: parent
        width: Math.min(win.width - 40, 440)
        title: qsTr("Desktop-Erweiterung")
        modal: true
        standardButtons: backend.canSetVirtualResolution() ? Dialog.Ok | Dialog.Cancel : Dialog.Close
        onOpened: virtualMode.currentIndex = virtualMode.find(backend.virtualResolution())
        onAccepted: {
            if (backend.canSetVirtualResolution())
                backend.saveVirtualResolution(virtualMode.currentText)
        }
        ColumnLayout {
            Label { text: qsTr("Auflösung des zusätzlichen Monitors") }
            ComboBox {
                id: virtualMode
                Layout.fillWidth: true
                model: backend.virtualResolutions()
                enabled: backend.canSetVirtualResolution()
            }
            Label {
                Layout.fillWidth: true
                visible: !backend.canSetVirtualResolution()
                text: qsTr("Die Auflösung wird von deinem Bildschirmfreigabe-Portal festgelegt.")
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
