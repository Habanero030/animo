import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import QtMultimedia
import QtQuick.Dialogs

ApplicationWindow {
    id: win
    width: 1100
    height: 720
    minimumWidth: 720
    minimumHeight: 480
    visible: true
    visibility: Window.AutomaticVisibility
    title: "Animo"
    color: theme.background

    Material.theme: theme.light ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.background: theme.background
    Material.foreground: theme.foreground

    readonly property bool rightToLeft: Qt.application.layoutDirection === Qt.RightToLeft
    property bool chromeVisible: true
    property bool scenePickerOpen: false
    property bool helpOpen: false
    // Our own fullscreen state, since the compositor doesn't reliably report
    // Window.visibility back as FullScreen on Wayland.
    property bool sceneFullscreen: false
    // How the animation fills the stage: 0 covers it (crops a little),
    // 1 fits inside it (may leave background), 2 stretches it.
    property int scaleMode: 0
    readonly property int scaleModeCount: 3

    function scaleModeName() {
        if (scaleMode === 0) return qsTr("Fill")
        if (scaleMode === 1) return qsTr("Fit")
        return qsTr("Stretch")
    }

    function cycleScaleMode() {
        scaleMode = (scaleMode + 1) % scaleModeCount
        showChrome()
    }

    function imageFillMode() {
        if (scaleMode === 1) return Image.PreserveAspectFit
        if (scaleMode === 2) return Image.Stretch
        return Image.PreserveAspectCrop
    }

    FontLoader {
        id: pixelFont
        source: "qrc:/fonts/VT323-Regular.ttf"
    }

    readonly property string cozyFont: pixelFont.status === FontLoader.Ready ? pixelFont.name : Qt.application.font.family

    font.family: cozyFont
    font.pixelSize: 20

    function showChrome() {
        chromeVisible = true
        hideTimer.restart()
    }

    // Pointer movement brings the chrome back. A MouseArea is used rather
    // than a HoverHandler: hover handlers also re-emit when the items under a
    // resting pointer appear or disappear, which would fight the auto-hide,
    // while a MouseArea's position only changes with real movement.
    MouseArea {
        id: sceneHover
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.NoButton
        property point lastPoint: Qt.point(-1, -1)
        onPositionChanged: (mouse) => {
            if (mouse.x === lastPoint.x && mouse.y === lastPoint.y)
                return
            lastPoint = Qt.point(mouse.x, mouse.y)
            win.showChrome()
        }
    }

    function toggleFullscreen() {
        sceneFullscreen = !sceneFullscreen
        win.visibility = sceneFullscreen ? Window.FullScreen : Window.Windowed
        if (sceneFullscreen)
            chromeVisible = false
        else
            showChrome()
    }

    Timer {
        id: hideTimer
        interval: 2200
        running: win.chromeVisible && !win.scenePickerOpen && !win.helpOpen
        repeat: false
        onTriggered: win.chromeVisible = false
    }

    // Auto-hide when mouse is idle over the scene.

    Shortcut { sequence: "F"; onActivated: toggleFullscreen() }
    Shortcut { sequence: "F11"; onActivated: toggleFullscreen() }
    Shortcut { sequence: "Space"; onActivated: { backend.togglePlaying(); showChrome() } }
    Shortcut { sequence: "Right"; onActivated: { backend.next(); showChrome() } }
    Shortcut { sequence: "Left"; onActivated: { backend.previous(); showChrome() } }
    Shortcut { sequence: "A"; onActivated: openAddDialog() }
    Shortcut { sequence: "Delete"; onActivated: { backend.removeCurrent(); showChrome() } }
    Shortcut { sequence: "S"; onActivated: { win.scenePickerOpen = !win.scenePickerOpen; showChrome() } }
    Shortcut { sequence: "Ctrl+O"; onActivated: openAddDialog() }
    Shortcut { sequence: "?"; onActivated: { win.helpOpen = !win.helpOpen; showChrome() } }
    Shortcut { sequence: "F1"; onActivated: { win.helpOpen = !win.helpOpen; showChrome() } }
    Shortcut { sequence: "Escape"; onActivated: {
        if (win.helpOpen) { win.helpOpen = false; return }
        if (win.scenePickerOpen) { win.scenePickerOpen = false; return }
        if (win.sceneFullscreen) { toggleFullscreen(); return }
    }}
    Shortcut { sequence: "Q"; onActivated: Qt.quit() }
    Shortcut { sequence: "Ctrl+Q"; onActivated: Qt.quit() }
    Shortcut { sequence: "+"; onActivated: { backend.speed = Math.min(3.0, backend.speed + 0.25); showChrome() } }
    Shortcut { sequence: "="; onActivated: { backend.speed = Math.min(3.0, backend.speed + 0.25); showChrome() } }
    Shortcut { sequence: "-"; onActivated: { backend.speed = Math.max(0.25, backend.speed - 0.25); showChrome() } }
    Shortcut { sequence: "0"; onActivated: { backend.speed = 1.0; showChrome() } }
    Shortcut { sequence: "M"; onActivated: cycleScaleMode() }

    // ── Scene display ───────────────────────────────────────────────
    Rectangle {
        id: stage
        anchors.fill: parent
        color: theme.background

        // Cute pixel backdrop grid
        Canvas {
            anchors.fill: parent
            visible: !win.sceneFullscreen
            opacity: 0.12
            onPaint: {
                const ctx = getContext("2d")
                ctx.clearRect(0, 0, width, height)
                ctx.fillStyle = theme.colors.selection || "#333333"
                const step = 24
                for (let y = 0; y < height; y += step) {
                    for (let x = 0; x < width; x += step) {
                        if (((x / step) + (y / step)) % 2 === 0)
                            ctx.fillRect(x, y, step, step)
                    }
                }
            }
            Component.onCompleted: requestPaint()
            onWidthChanged: requestPaint()
            onHeightChanged: requestPaint()
        }

        Item {
            id: mediaFrame
            anchors.fill: parent

            // Image / GIF / APNG / WebP animation
            AnimatedImage {
                id: animated
                objectName: "sceneImage"
                anchors.fill: parent
                anchors.margins: win.sceneFullscreen ? 0 : 24
                anchors.topMargin: win.sceneFullscreen ? 0 : (win.chromeVisible ? topBar.height + 18 : 24)
                anchors.bottomMargin: win.sceneFullscreen ? 0 : (win.chromeVisible ? bottomBar.height + 18 : 24)
                visible: backend.currentKind !== "video" && backend.currentSource !== ""
                source: visible ? backend.currentSource : ""
                fillMode: win.imageFillMode()
                smooth: false
                mipmap: false
                asynchronous: true
                cache: true
                playing: backend.playing && visible
                speed: backend.speed

                onStatusChanged: {
                    if (status === Image.Error)
                        backend.mediaError(qsTr("Couldn't load this animation."))
                }
            }

            // Soft pixel frame around the image
            Rectangle {
                visible: animated.visible && animated.status === Image.Ready && !win.sceneFullscreen
                x: animated.x + (animated.width - animated.paintedWidth) / 2 - 6
                y: animated.y + (animated.height - animated.paintedHeight) / 2 - 6
                width: animated.paintedWidth + 12
                height: animated.paintedHeight + 12
                color: "transparent"
                border.color: theme.accent
                border.width: 3
                radius: 0
                opacity: 0.45
            }

            // Video (mp4/webm/mkv/mov) loaded only when needed.
            Loader {
                id: videoLoader
                anchors.fill: parent
                anchors.margins: win.sceneFullscreen ? 0 : 24
                anchors.topMargin: win.sceneFullscreen ? 0 : (win.chromeVisible ? topBar.height + 18 : 24)
                anchors.bottomMargin: win.sceneFullscreen ? 0 : (win.chromeVisible ? bottomBar.height + 18 : 24)
                active: backend.currentKind === "video" && backend.currentSource !== ""
                sourceComponent: videoComponent
            }

            Component {
                id: videoComponent
                Item {
                    anchors.fill: parent

                    VideoOutput {
                        id: videoOut
                        anchors.fill: parent
                        fillMode: win.scaleMode === 1 ? VideoOutput.PreserveAspectFit
                                   : win.scaleMode === 2 ? VideoOutput.Stretch
                                   : VideoOutput.PreserveAspectCrop
                        smooth: false
                    }

                    MediaPlayer {
                        id: player
                        source: backend.currentSource
                        videoOutput: videoOut
                        audioOutput: AudioOutput { muted: true; volume: 0 }
                        loops: MediaPlayer.Infinite
                        playbackRate: backend.speed
                        Component.onCompleted: if (backend.playing) play()
                    }

                    Connections {
                        target: backend
                        function onPlayingChanged() {
                            if (backend.playing) player.play()
                            else player.pause()
                        }
                        function onCurrentSourceChanged() {
                            player.source = backend.currentSource
                            if (backend.playing) player.play()
                        }
                        function onSpeedChanged() {
                            player.playbackRate = backend.speed
                        }
                    }

                    Rectangle {
                        visible: videoOut.contentRect.width > 0 && !win.sceneFullscreen
                        x: videoOut.x + videoOut.contentRect.x - 6
                        y: videoOut.y + videoOut.contentRect.y - 6
                        width: videoOut.contentRect.width + 12
                        height: videoOut.contentRect.height + 12
                        color: "transparent"
                        border.color: theme.accent
                        border.width: 3
                        radius: 0
                        opacity: 0.45
                    }
                }
            }

            // Empty state
            ColumnLayout {
                anchors.centerIn: parent
                visible: backend.count === 0
                spacing: 14

                Label {
                    Layout.alignment: Qt.AlignHCenter
                    text: "animo"
                    font.pixelSize: 72
                    font.bold: false
                    color: theme.accent
                    opacity: 0.95
                }
                Label {
                    Layout.alignment: Qt.AlignHCenter
                    text: qsTr("No animations yet")
                    font.pixelSize: 30
                    color: theme.foreground
                }
                Label {
                    Layout.alignment: Qt.AlignHCenter
                    text: qsTr("Press A to add a GIF, video, or image")
                    color: theme.colors.muted || theme.foreground
                    font.pixelSize: 22
                }
                Button {
                    id: emptyAddButton
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 8
                    text: qsTr("Add animation")
                    highlighted: true
                    Material.roundedScale: theme.radius
                    onClicked: openAddDialog()
                    contentItem: Label {
                        text: emptyAddButton.text
                        font: emptyAddButton.font
                        color: theme.accentForeground
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                }
            }
        }
    }

    // ── Top bar ─────────────────────────────────────────────────────
    Rectangle {
        id: topBar
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: 68
        color: Qt.rgba(theme.background.r, theme.background.g, theme.background.b, 0.84)
        opacity: win.chromeVisible ? 1 : 0
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: 180 } }


        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 1
            color: theme.colors.selection || theme.accent
            opacity: 0.5
        }

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 18
            anchors.rightMargin: 18
            spacing: 12

            Label {
                text: "animo"
                font.pixelSize: 34
                font.bold: false
                color: theme.accent
            }

            Rectangle {
                Layout.preferredWidth: 1
                Layout.preferredHeight: 20
                color: theme.colors.selection || theme.foreground
                opacity: 0.5
            }

            Label {
                Layout.fillWidth: true
                text: backend.currentName || qsTr("No scene")
                font.pixelSize: 24
                elide: Text.ElideRight
                color: theme.foreground
            }

            Label {
                text: backend.count > 0 ? (backend.currentIndex + 1) + " / " + backend.count : ""
                color: theme.colors.muted || theme.foreground
                font.pixelSize: 20
            }

            ToolButton {
                text: win.sceneFullscreen ? "❐" : "⛶"
                font.pixelSize: 16
                onClicked: toggleFullscreen()
                ToolTip.visible: hovered
                ToolTip.text: win.sceneFullscreen ? qsTr("Exit fullscreen (F)") : qsTr("Fullscreen (F)")
                Material.roundedScale: theme.radius
            }
        }
    }

    // ── Bottom controls ─────────────────────────────────────────────
    Rectangle {
        id: bottomBar
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 92
        color: Qt.rgba(theme.background.r, theme.background.g, theme.background.b, 0.84)
        opacity: win.chromeVisible ? 1 : 0
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: 180 } }


        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            height: 1
            color: theme.colors.selection || theme.accent
            opacity: 0.5
        }

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 18
            anchors.rightMargin: 18
            spacing: 10

            Button {
                text: qsTr("Scenes")
                Material.roundedScale: theme.radius
                onClicked: { win.scenePickerOpen = !win.scenePickerOpen; showChrome() }
            }

            Button {
                text: qsTr("Add")
                Material.roundedScale: theme.radius
                onClicked: openAddDialog()
            }

            Item { Layout.fillWidth: true }

            ToolButton {
                text: "⏮"
                font.pixelSize: 24
                onClicked: { backend.previous(); showChrome() }
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Previous (Left)")
                Material.roundedScale: theme.radius
            }

            Button {
                id: playButton
                text: backend.playing ? qsTr("Pause") : qsTr("Play")
                highlighted: true
                Material.roundedScale: theme.radius
                onClicked: { backend.togglePlaying(); showChrome() }
                contentItem: Label {
                    text: playButton.text
                    font: playButton.font
                    color: theme.accentForeground
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }

            ToolButton {
                text: "⏭"
                font.pixelSize: 18
                onClicked: { backend.next(); showChrome() }
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Next (Right)")
                Material.roundedScale: theme.radius
            }

            Item { Layout.fillWidth: true }

            Label {
                text: qsTr("Speed")
                color: theme.colors.muted || theme.foreground
                font.pixelSize: 20
            }

            Slider {
                id: speedSlider
                from: 0.25
                to: 3.0
                stepSize: 0.25
                snapMode: Slider.SnapAlways
                value: backend.speed
                Layout.preferredWidth: 160
                onMoved: { backend.speed = value; showChrome() }
                Material.roundedScale: theme.radius
            }

            Label {
                text: backend.speed.toFixed(2) + "x"
                color: theme.foreground
                font.pixelSize: 20
                Layout.preferredWidth: 56
            }
        }
    }

    // ── Scene picker drawer ─────────────────────────────────────────
    Rectangle {
        id: picker
        anchors.top: topBar.bottom
        anchors.left: parent.left
        anchors.topMargin: 12
        anchors.leftMargin: 12
        width: Math.min(240, parent.width * 0.24)
        height: Math.min(parent.height - topBar.height - bottomBar.height - 24, 420)
        radius: Math.min(8, theme.radius)
        color: Qt.rgba(theme.background.r, theme.background.g, theme.background.b, 0.92)
        border.color: theme.colors.selection || theme.accent
        border.width: 1
        visible: win.scenePickerOpen
        opacity: visible ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: 150 } }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 8

            RowLayout {
                Layout.fillWidth: true
                Label {
                    Layout.fillWidth: true
                    text: qsTr("Scenes")
                    font.pixelSize: 26
                    font.bold: false
                    color: theme.foreground
                    elide: Text.ElideRight
                }
                Label {
                    text: backend.count
                    color: theme.colors.muted || theme.foreground
                    font.pixelSize: 18
                }
            }

            ListView {
                id: sceneList
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: backend.animations
                spacing: 4
                currentIndex: backend.currentIndex

                delegate: Rectangle {
                    required property int index
                    required property string name
                    required property string kind
                    required property bool builtIn
                    width: ListView.view.width
                    height: 40
                    radius: Math.min(4, theme.radius)
                    color: ListView.isCurrentItem ? (theme.colors.selection || theme.accent)
                                                 : (hovered ? Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.12) : "transparent")

                    property bool hovered: mouse.containsMouse

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 8
                        anchors.rightMargin: 8
                        spacing: 8

                        Label {
                            text: kind === "video" ? ">" : "*"
                            font.pixelSize: 16
                            color: theme.accent
                        }
                        Label {
                            Layout.fillWidth: true
                            text: name
                            elide: Text.ElideRight
                            color: theme.foreground
                            font.pixelSize: 20
                        }
                    }

                    MouseArea {
                        id: mouse
                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: {
                            backend.currentIndex = index
                            showChrome()
                        }
                        onDoubleClicked: {
                            backend.currentIndex = index
                            win.scenePickerOpen = false
                            showChrome()
                        }
                    }
                }

                Label {
                    anchors.centerIn: parent
                    visible: backend.count === 0
                    text: qsTr("No scenes yet")
                    color: theme.colors.muted || theme.foreground
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 6

                Button {
                    Layout.fillWidth: true
                    text: qsTr("Add files")
                    Material.roundedScale: theme.radius
                    onClicked: openAddDialog()
                }
                Button {
                    Layout.fillWidth: true
                    text: qsTr("Open folder")
                    Material.roundedScale: theme.radius
                    onClicked: backend.revealLibrary()
                }
                Button {
                    Layout.fillWidth: true
                    text: qsTr("Remove")
                    enabled: backend.count > 0 && !backend.currentBuiltIn
                    Material.roundedScale: theme.radius
                    onClicked: { backend.removeCurrent(); showChrome() }
                }
            }
        }
    }

    // ── Help overlay ────────────────────────────────────────────────
    Rectangle {
        anchors.fill: parent
        visible: win.helpOpen
        color: Qt.rgba(0, 0, 0, 0.45)

        MouseArea { anchors.fill: parent; onClicked: win.helpOpen = false }

        Rectangle {
            id: helpCard
            width: Math.min(560, parent.width - 48)
            height: Math.min(helpCol.implicitHeight + 48, parent.height - 48)
            anchors.centerIn: parent
            radius: theme.radius
            color: theme.background
            border.color: theme.colors.selection || theme.accent
            border.width: 1

            Flickable {
                anchors.fill: parent
                anchors.margins: 24
                contentHeight: helpCol.implicitHeight
                clip: true

                ColumnLayout {
                    id: helpCol
                    width: parent.width
                    spacing: 10

                    Label {
                        text: qsTr("Animo shortcuts")
                        font.pixelSize: 38
                        font.bold: false
                        color: theme.accent
                    }

                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        color: theme.colors.muted || theme.foreground
                        text: qsTr("A cute ambient animation player for your second screen.")
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        columnSpacing: 24
                        rowSpacing: 8

                        Label { text: "Space"; font.bold: true; color: theme.foreground }
                        Label { text: qsTr("Play / pause"); color: theme.foreground }

                        Label { text: "Left / Right"; font.bold: true; color: theme.foreground }
                        Label { text: qsTr("Previous / next scene"); color: theme.foreground }

                        Label { text: "F / F11"; font.bold: true; color: theme.foreground }
                        Label { text: qsTr("Toggle fullscreen"); color: theme.foreground }

                        Label { text: "A / Ctrl+O"; font.bold: true; color: theme.foreground }
                        Label { text: qsTr("Add animations"); color: theme.foreground }

                        Label { text: "S"; font.bold: true; color: theme.foreground }
                        Label { text: qsTr("Show / hide scene list"); color: theme.foreground }

                        Label { text: "+ / - / 0"; font.bold: true; color: theme.foreground }
                        Label { text: qsTr("Speed up / down / reset"); color: theme.foreground }

                        Label { text: "M"; font.bold: true; color: theme.foreground }
                        Label { text: qsTr("Fill / fit / stretch the scene"); color: theme.foreground }

                        Label { text: "Delete"; font.bold: true; color: theme.foreground }
                        Label { text: qsTr("Remove selected user scene"); color: theme.foreground }

                        Label { text: "? / F1"; font.bold: true; color: theme.foreground }
                        Label { text: qsTr("Show this help"); color: theme.foreground }

                        Label { text: "Q"; font.bold: true; color: theme.foreground }
                        Label { text: qsTr("Quit"); color: theme.foreground }
                    }

                    Label {
                        Layout.fillWidth: true
                        Layout.topMargin: 8
                        wrapMode: Text.Wrap
                        color: theme.colors.muted || theme.foreground
                        text: qsTr("Supported formats: GIF, PNG, APNG, WebP, BMP, MP4, WebM, MKV, MOV. Drop files onto the window to add them.")
                    }
                }
            }
        }
    }

    // ── Status toast ────────────────────────────────────────────────
    Rectangle {
        id: toast
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: bottomBar.top
        anchors.bottomMargin: 18
        radius: Math.min(6, theme.radius)
        color: Qt.rgba(theme.background.r, theme.background.g, theme.background.b, 0.92)
        border.color: theme.colors.selection || theme.accent
        border.width: 1
        visible: opacity > 0
        opacity: 0
        width: toastLabel.implicitWidth + 28
        height: toastLabel.implicitHeight + 16

        Label {
            id: toastLabel
            anchors.centerIn: parent
            color: theme.foreground
            text: backend.status
        }

        Timer {
            id: toastTimer
            interval: 2400
            onTriggered: toast.opacity = 0
        }

        Connections {
            target: backend
            function onStatusChanged() {
                if (backend.status !== "") {
                    toast.opacity = 1
                    toastTimer.restart()
                }
            }
            function onMediaError(message) {
                toastLabel.text = message
                toast.opacity = 1
                toastTimer.restart()
            }
        }

        Behavior on opacity { NumberAnimation { duration: 180 } }
    }

    // ── File picker / drag-drop ─────────────────────────────────────
    // Primary path is the xdg-desktop-portal picker from C++. The Qt dialog is a fallback.
    FileDialog {
        id: fallbackDialog
        title: qsTr("Add animations")
        fileMode: FileDialog.OpenFiles
        nameFilters: [backend.filterString, qsTr("All files") + " (*)"]
        onAccepted: {
            backend.addAnimations(selectedFiles)
            showChrome()
        }
    }

    function openAddDialog() {
        // The picker opens as its own window, which a fullscreen scene would
        // hide behind, so leave fullscreen while choosing files.
        if (win.sceneFullscreen)
            toggleFullscreen()
        showChrome()
        // The portal picker is the desktop-native one; the Qt dialog is the fallback.
        if (filePicker && filePicker.available)
            filePicker.openAnimations()
        else
            fallbackDialog.open()
    }

    DropArea {
        anchors.fill: parent
        keys: ["text/uri-list"]
        onEntered: (drag) => {
            drag.acceptProposedAction()
            showChrome()
        }
        onDropped: (drop) => {
            if (drop.hasUrls) {
                backend.addAnimations(drop.urls)
            }
            showChrome()
        }
    }

    Component.onCompleted: showChrome()


}
