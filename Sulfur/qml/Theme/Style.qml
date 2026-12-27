import QtQuick

pragma Singleton

QtObject {

    //
    // Layout
    //

    readonly property real tinySpacing: 2
    readonly property real smallSpacing: 4
    readonly property real mediumSpacing: 8
    readonly property real largeSpacing: 16
    readonly property real hugeSpacing: 32

    readonly property real glyphCompensation: SulfurSettings.fontTheme == 2 ? -4 : 0
    readonly property real zeroTextSpacing: glyphCompensation
    readonly property real smallTextSpacing: smallSpacing + glyphCompensation
    readonly property real mediumTextSpacing: mediumSpacing + glyphCompensation

    //
    // Appearance
    //

    readonly property int radius: 4

    //
    // Dimensions
    //

    readonly property int iconSmall: 16
    readonly property int iconMedium: 22
    readonly property int iconLarge: 30
    readonly property int iconHuge: 60

    // Height of one item in the command bar (menu bar item, toolbar button)
    readonly property int barItemHeight: 28

    // Toolbars show either small flat icons or large buttons with a frame
    readonly property bool largeToolbar: SulfurSettings.toolbarStyle === 1
    readonly property int toolbarPadding: largeToolbar ? mediumSpacing : 0
    readonly property int toolbarSpacing: largeToolbar ? smallSpacing : 0

    //
    // Typography
    //

    readonly property real _baseSize: Qt.application.font.pixelSize
    readonly property real heading: _baseSize * 2.0
    readonly property real huge: _baseSize * 1.5
    readonly property real large: _baseSize * 1.25
    readonly property real regular: _baseSize
    readonly property real small: _baseSize * 0.85
    readonly property real tiny: _baseSize * 0.75
}
