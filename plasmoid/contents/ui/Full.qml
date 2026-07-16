import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.plasma.plasmoid
import com.kdear 1.0

// Nothing-X-inspired dark UI: rounded cards, circular icon toggles for noise
// cancellation, compact Bass/EQ cards. Always-dark to match the brand look
// (not theme-adaptive). Backed by the in-process com.kdear plugin (KdearState).
Item {
    id: root
    readonly property real contentH: col.implicitHeight + 24
    implicitWidth: 340
    implicitHeight: contentH
    Layout.preferredWidth: 340
    Layout.minimumWidth: 320
    Layout.preferredHeight: contentH
    Layout.minimumHeight: contentH
    Layout.maximumHeight: contentH

    // ── Palette ───────────────────────────────────────────────────────────
    readonly property color cBg:      "#000000"
    readonly property color cCard:    "#141416"
    readonly property color cCard2:   "#1d1d20"
    readonly property color cText:    "#ffffff"
    readonly property color cSub:     "#8a8a8a"
    readonly property color cLine:    "#3a3a3a"
    readonly property color cGood:    "#41d07f"

    // ── Device state (via plugin) ─────────────────────────────────────────
    readonly property var s: (typeof KdearState !== "undefined") ? KdearState : null
    readonly property int  connState: (s && s.connectionState !== undefined) ? s.connectionState : 0
    readonly property var  devList:   (s && s.devices)         ? s.devices         : []
    readonly property real leftBat:   (s && s.leftBattery  !== undefined) ? s.leftBattery  : -1
    readonly property real rightBat:  (s && s.rightBattery !== undefined) ? s.rightBattery : -1
    readonly property real caseBat:   (s && s.caseBattery  !== undefined) ? s.caseBattery  : -1
    readonly property int  ancMode:   (s && s.ancMode      !== undefined) ? s.ancMode      : -1
    readonly property int  eqPreset:  (s && s.eqPreset     !== undefined) ? s.eqPreset     : -1
    readonly property int  bassLvl:   (s && s.bassLevel    !== undefined) ? s.bassLevel    : 0
    readonly property bool bassOn:    (s && s.bassEnabled  !== undefined) ? s.bassEnabled  : false
    readonly property string lastErr: (s && s.lastError)   ? s.lastError : ""

    // Model profile (feature gating + assets). Fall back to CMF Buds 2 Pro.
    readonly property string modelName:     (s && s.modelName)   ? s.modelName   : "CMF Buds 2 Pro"
    readonly property string assetPrefix:   (s && s.assetPrefix) ? s.assetPrefix : "espeon_black"
    readonly property bool   hasANC:         s ? s.hasANC         : true
    readonly property bool   hasAncStrength: s ? s.hasAncStrength : true
    readonly property bool   hasEQ:          s ? s.hasEQ          : true
    readonly property bool   hasBass:        s ? s.hasBass        : true
    function asset(part) { return "../assets/" + assetPrefix + "_" + part + ".webp" }

    // ── Optimistic UI (BT ack lag ~100-500ms) ─────────────────────────────
    property int pendingAnc: -1
    property int pendingEq:  -1
    property int pendingBass: -2       // -2 none, -1 off, 1..5 level
    property int lastNc: 0x04          // remembered NC level for the "On" circle

    readonly property int  effAnc:    pendingAnc  !== -1 ? pendingAnc  : ancMode
    readonly property int  effEq:     pendingEq   !== -1 ? pendingEq   : eqPreset
    readonly property bool effBassOn: pendingBass !== -2 ? pendingBass !== -1 : bassOn
    readonly property int  effBassLvl:pendingBass  >  0  ? pendingBass : bassLvl

    Timer {
        id: pendingReset
        interval: 2500
        onTriggered: { root.pendingAnc = -1; root.pendingEq = -1; root.pendingBass = -2 }
    }

    function isNC(m) { return m===0x01 || m===0x02 || m===0x03 || m===0x04 }
    function anc(m)  { pendingAnc = m; if (isNC(m)) lastNc = m; pendingReset.restart(); if (s) s.setANC(m) }
    function ancOn() { anc(isNC(effAnc) ? effAnc : lastNc) }
    function eq(p)   { pendingEq = p; pendingReset.restart(); if (s) s.setEQ(p) }
    function bass(en, lvl) { pendingBass = en ? lvl : -1; pendingReset.restart(); if (s) s.setBass(en, lvl) }

    function bat(v) { return v >= 0 ? Math.round(v) + "%" : "--" }
    // EQ presets. `wire` is the device's actual preset byte (its order differs
    // from a nice display order); the list order is how we lay out the buttons.
    readonly property var eqPresets: [
        { name: "Dirac Opteo",   wire: 0 },
        { name: "Pop",           wire: 3 },
        { name: "Rock",          wire: 1 },
        { name: "Clásica",       wire: 5 },
        { name: "Electrónica",   wire: 2 },
        { name: "Mejorar Voces", wire: 4 },
        { name: "Personalizado", wire: 6 }
    ]
    function eqName(wire) {
        for (var i = 0; i < eqPresets.length; i++)
            if (eqPresets[i].wire === wire) return eqPresets[i].name
        return "--"
    }
    function connName(c) { return c===1?"Scanning...":c===2?"Connecting...":c===3?"Connected":"Disconnected" }

    // ════════════════════════════════════════════════════════════════════
    //  Reusable pieces
    // ════════════════════════════════════════════════════════════════════

    // Minimal vector glyph drawn on a Canvas — no external assets.
    component Glyph: Canvas {
        property string kind: "on"
        property color tint: "#ffffff"
        implicitWidth: 26; implicitHeight: 26
        onKindChanged: requestPaint()
        onTintChanged: requestPaint()
        onPaint: {
            var ctx = getContext("2d"); ctx.reset()
            ctx.strokeStyle = tint; ctx.fillStyle = tint; ctx.lineWidth = 2
            var cx = width/2, cy = height/2, i, a
            if (kind === "on") {
                ctx.beginPath(); ctx.arc(cx, cy, 9, 0, 2*Math.PI); ctx.stroke()
                ctx.beginPath(); ctx.arc(cx, cy, 2.6, 0, 2*Math.PI); ctx.fill()
            } else if (kind === "trans") {
                ctx.beginPath(); ctx.arc(cx, cy, 3, 0, 2*Math.PI); ctx.fill()
                for (i = 0; i < 8; i++) {
                    a = i*Math.PI/4
                    ctx.beginPath()
                    ctx.moveTo(cx+6*Math.cos(a), cy+6*Math.sin(a))
                    ctx.lineTo(cx+9.5*Math.cos(a), cy+9.5*Math.sin(a))
                    ctx.stroke()
                }
            } else if (kind === "off") {
                ctx.beginPath(); ctx.arc(cx, cy, 9, 0, 2*Math.PI); ctx.stroke()
                ctx.beginPath(); ctx.moveTo(cx-6.2, cy-6.2); ctx.lineTo(cx+6.2, cy+6.2); ctx.stroke()
            } else if (kind === "eq") {
                var hs = [6, 11, 8]
                for (i = 0; i < 3; i++) {
                    var x = cx - 6 + i*6
                    ctx.beginPath(); ctx.moveTo(x, cy+7); ctx.lineTo(x, cy+7-hs[i]); ctx.stroke()
                }
            }
        }
    }

    // Big circular toggle (noise-cancellation modes).
    component CircleToggle: ColumnLayout {
        id: tg
        property string label: ""
        property string kind: "on"
        property bool active: false
        signal clicked()
        Layout.fillWidth: true
        spacing: 6
        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            implicitWidth: 58; implicitHeight: 58; radius: 29
            color: tg.active ? root.cText : "transparent"
            border.color: tg.active ? root.cText : root.cLine
            border.width: 1.5
            Behavior on color { ColorAnimation { duration: 120 } }
            Glyph {
                anchors.centerIn: parent
                kind: tg.kind
                tint: tg.active ? root.cBg : root.cSub
            }
            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: tg.clicked() }
        }
        Text {
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: tg.label
            color: tg.active ? root.cText : root.cSub
            font.pixelSize: 11
            elide: Text.ElideRight
        }
    }

    // Small rounded pill (levels / EQ presets).
    component Pill: QQC2.AbstractButton {
        property bool active: false
        Layout.fillWidth: true
        implicitHeight: 30
        background: Rectangle {
            radius: 15
            color: parent.active ? root.cText
                 : parent.hovered ? Qt.rgba(1,1,1,0.14) : Qt.rgba(1,1,1,0.07)
            Behavior on color { ColorAnimation { duration: 100 } }
        }
        contentItem: Text {
            text: parent.text; font.pixelSize: 11
            color: parent.active ? root.cBg : "#d0d0d0"
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
    }

    // Card container.
    component Card: Rectangle {
        default property alias content: inner.data
        Layout.fillWidth: true
        radius: 18
        color: root.cCard
        implicitHeight: inner.implicitHeight + 28
        ColumnLayout {
            id: inner
            anchors.fill: parent
            anchors.margins: 14
            spacing: 10
        }
    }

    // ── Dark backdrop ──────────────────────────────────────────────────────
    Rectangle { anchors.fill: parent; color: root.cBg }

    // ════════════════════════════════════════════════════════════════════
    ColumnLayout {
        id: col
        anchors.fill: parent
        anchors.margins: 12
        spacing: 10

        // ── Header: earbud photos + name + battery ──────────────────────────
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 104

            component Bud: Column {
                property alias image: img.source
                property string amount: "--"
                property string tag: ""
                property real imgW: 62
                spacing: 2
                Image {
                    id: img
                    width: parent.imgW; height: 60
                    fillMode: Image.PreserveAspectFit
                    anchors.horizontalCenter: parent.horizontalCenter
                    opacity: root.connState === 3 ? 1.0 : 0.35
                    Behavior on opacity { NumberAnimation { duration: 200 } }
                }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: parent.amount; color: root.cText
                    font.pixelSize: 12; font.bold: true
                }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: parent.tag; color: root.cSub; font.pixelSize: 9
                }
            }

            Bud {
                anchors.left: parent.left; anchors.verticalCenter: parent.verticalCenter
                image: root.asset("left"); amount: root.bat(root.leftBat); tag: "L"
            }
            Bud {
                anchors.horizontalCenter: parent.horizontalCenter; anchors.verticalCenter: parent.verticalCenter
                image: root.asset("case"); imgW: 70; amount: root.bat(root.caseBat); tag: "Case"
            }
            Bud {
                anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
                image: root.asset("right"); amount: root.bat(root.rightBat); tag: "R"
            }
        }

        Text {
            Layout.alignment: Qt.AlignHCenter
            text: root.modelName
            color: root.cText; font.pixelSize: 16; font.bold: true
        }
        Text {
            Layout.alignment: Qt.AlignHCenter
            text: root.connName(root.connState)
            color: root.connState === 3 ? root.cGood : root.cSub
            font.pixelSize: 11
        }

        // ── Disconnected: scan / device list ────────────────────────────────
        Card {
            visible: root.connState !== 3
            Text { text: "Devices"; color: root.cText; font.pixelSize: 13; font.bold: true }
            QQC2.Button {
                text: root.connState === 1 ? "Scanning..." : "Scan paired devices"
                Layout.fillWidth: true
                onClicked: { console.log("Scan button clicked, root.s:", root.s); if (root.s) root.s.startScan() }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4
                Repeater {
                    model: root.devList
                    delegate: Pill {
                        required property string modelData
                        text: modelData.split("\t")[0]
                        onClicked: if (root.s) root.s.connectDevice(modelData)
                    }
                }
            }
        }

        // ── Noise cancellation ──────────────────────────────────────────────
        Card {
            visible: root.connState === 3 && root.hasANC
            Text { text: "Noise cancellation"; color: root.cText; font.pixelSize: 13; font.bold: true }

            RowLayout {
                Layout.fillWidth: true
                spacing: 4
                CircleToggle {
                    label: "On"; kind: "on"
                    active: root.isNC(root.effAnc)
                    onClicked: root.ancOn()
                }
                CircleToggle {
                    label: "Transparency"; kind: "trans"
                    active: root.effAnc === 0x07
                    onClicked: root.anc(0x07)
                }
                CircleToggle {
                    label: "Off"; kind: "off"
                    active: root.effAnc === 0x05
                    onClicked: root.anc(0x05)
                }
            }

            // Levels appear when "On" is active (models with a strength ladder).
            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                visible: root.isNC(root.effAnc) && root.hasAncStrength
                Pill { text: "Low";      active: root.effAnc===0x03; onClicked: root.anc(0x03) }
                Pill { text: "Mid";      active: root.effAnc===0x02; onClicked: root.anc(0x02) }
                Pill { text: "Strong";   active: root.effAnc===0x01; onClicked: root.anc(0x01) }
                Pill { text: "Adaptive"; active: root.effAnc===0x04; onClicked: root.anc(0x04) }
            }
        }

        // ── Bass enhancement ─────────────────────────────────────────────────
        Card {
            visible: root.connState === 3 && root.hasBass
            RowLayout {
                Layout.fillWidth: true
                ColumnLayout {
                    spacing: 2
                    Text { text: "Bass enhancement"; color: root.cText; font.pixelSize: 13; font.bold: true }
                    Text {
                        text: root.effBassOn ? "Level " + root.effBassLvl : "Off"
                        color: root.cSub; font.pixelSize: 11
                    }
                }
                Item { Layout.fillWidth: true }
                QQC2.Switch {
                    checked: root.effBassOn
                    onToggled: root.bass(checked, root.effBassLvl > 0 ? root.effBassLvl : 3)
                }
            }
            // Drag the slider to set the level — big, obvious target.
            QQC2.Slider {
                Layout.fillWidth: true
                from: 1; to: 5; stepSize: 1; snapMode: QQC2.Slider.SnapAlways
                enabled: root.effBassOn
                opacity: root.effBassOn ? 1.0 : 0.4
                value: root.effBassLvl > 0 ? root.effBassLvl : 1
                onMoved: root.bass(true, value)
            }
        }

        // ── Equaliser ──────────────────────────────────────────────────────
        Card {
            visible: root.connState === 3 && root.hasEQ
            RowLayout {
                Layout.fillWidth: true
                Glyph { kind: "eq"; tint: root.cSub }
                Text { text: "Equaliser"; color: root.cText; font.pixelSize: 13; font.bold: true }
                Item { Layout.fillWidth: true }
                Text { text: root.eqName(root.effEq); color: root.cSub; font.pixelSize: 11 }
            }
            GridLayout {
                Layout.fillWidth: true
                columns: 3
                rowSpacing: 6
                columnSpacing: 6
                Repeater {
                    model: root.eqPresets
                    delegate: Pill {
                        required property var modelData
                        text: modelData.name
                        active: root.effEq === modelData.wire
                        onClicked: root.eq(modelData.wire)
                    }
                }
            }
        }

        // ── Footer ───────────────────────────────────────────────────────────
        Text {
            visible: root.lastErr !== ""
            text: root.lastErr; color: "#ff6b6b"
            font.pixelSize: 11; Layout.fillWidth: true; wrapMode: Text.Wrap
        }

        QQC2.Button {
            visible: root.connState === 3
            text: "Disconnect"
            flat: true
            Layout.alignment: Qt.AlignHCenter
            onClicked: if (root.s) root.s.disconnectDevice()
        }
    }
}
