pragma Singleton

import QtQuick

QtObject {
    readonly property color windowBackground: "#f5f9ff"
    readonly property color sidebarBackground: "#edf4ff"
    readonly property color surface: "#ffffff"
    readonly property color surfaceMuted: "#f7faff"
    readonly property color border: "#d8e5f7"
    readonly property color primary: "#2168ed"
    readonly property color primaryHover: "#155ad6"
    readonly property color primaryPressed: "#1049b8"
    readonly property color text: "#12274b"
    readonly property color textMuted: "#506589"
    readonly property color textSubtle: "#7183a1"
    readonly property color infoBackground: "#eaf3ff"
    readonly property color infoBorder: "#b9d5ff"
    readonly property color infoText: "#24518f"
    readonly property color errorBackground: "#fff0f0"
    readonly property color errorBorder: "#f2b5b5"
    readonly property color errorText: "#9b2c2c"
    readonly property int contentMargin: 40
    readonly property int compactContentMargin: 24
    readonly property int cardRadius: 16
}
