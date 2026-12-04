import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Deadlock.Native
import "UpdateText.js" as UpdateText

// The Library's "check for updates and fixes" control. Routine progress and results show here, on the
// button and beside it, and never in a banner that would move the rest of the window.
RowLayout {
    id: root
    // A LibraryModel; left untyped so UI checks can drive it with a stand-in.
    property var library: null
    // A narrow header shows the button as an icon (its tooltip carries the name) and keeps a short status text.
    property bool compact: false
    readonly property bool checking: !!library && (!!library.updatesChecking || !!library.healthChecking)
    readonly property bool onActiveProfile: !!library && library.activeProfileId === library.viewedProfileId
    readonly property bool failed: !!library && (!!library.updatesError || !!library.updatesOffline)
    // Set by a click on the button, with the last finished check's time at that moment. Only a check the player
    // asked for, which finished (the time moved on), is confirmed; an aborted or failed one shows nothing.
    property bool manualCheck: false
    property real checkedAtClick: 0
    property bool confirmUpToDate: false
    property real nowSeconds: Date.now() / 1000
    readonly property string statusText: !library || failed ? ""
        : checking ? (compact ? qsTr("Checking…") : "")
        : confirmUpToDate ? qsTr("No updates found")
        : UpdateText.checkedLabel(library.lastUpdateCheck, nowSeconds)
    spacing: Theme.spacing8
    onCheckingChanged: {
        nowSeconds = Date.now() / 1000
        if (checking) { confirmUpToDate = false; return }
        if (manualCheck) {
            manualCheck = false
            if (!failed && Number(library.lastUpdateCheck) > checkedAtClick && Number(library.updateCount) === 0 && !(library.health || {}).error) {
                confirmUpToDate = true
                confirmTimer.restart()
            }
        }
    }
    Timer { id: confirmTimer; interval: 6000; onTriggered: root.confirmUpToDate = false }
    // The relative time stays honest while the page is open.
    Timer { interval: 30000; repeat: true; running: root.visible; onTriggered: root.nowSeconds = Date.now() / 1000 }
    Label {
        objectName: "updateCheckedLabel"
        Layout.minimumWidth: 0
        Layout.maximumWidth: root.compact ? 92 : 160
        visible: !!root.library && !!root.library.nativeMode && text !== ""
        text: root.statusText
        textFormat: Text.PlainText
        elide: Text.ElideRight
        color: Theme.secondary
        font.pointSize: Theme.small
    }
    Button {
        id: checkButton
        objectName: "checkUpdatesButton"
        visible: !!root.library && !!root.library.nativeMode
        flat: true
        icon.source: Theme.icon("refresh")
        text: root.checking ? qsTr("Checking…") : qsTr("Check for updates and fixes")
        display: root.compact ? AbstractButton.IconOnly : AbstractButton.TextBesideIcon
        Accessible.name: text
        enabled: !!root.library && !root.library.busy && !root.library.loading && !root.checking && root.onActiveProfile
        ToolTip.visible: hovered
        ToolTip.text: !root.onActiveProfile ? qsTr("Switch to the active profile to check updates and fixes together.")
                      : root.compact ? qsTr("Check for updates and fixes") : qsTr("Checks your mods for updates and fixes.")
        onClicked: {
            root.checkedAtClick = Number(root.library.lastUpdateCheck) || 0
            const started = root.library.checkForUpdates()
            root.library.checkModHealth()
            root.manualCheck = started
        }
    }
}
