import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Sulfur

// Layout:
//
//                ---                  ---------                  ---                   -------------
// <-- indent -->| l |<-- lspacing -->| control |<-- rspacing -->| r |<-- aspacing --> | attachments |
//                ---                  ---------                  ---                   -------------
//
// A RowLayout itself, rather than an Item wrapping an anchors.fill inner
// RowLayout -- that older shape derived implicitWidth/Height from a child
// that was, in turn, sized from this item's own width/height, which is a
// real (if usually latent) feedback loop once SuLabeled ends up nested
// inside other flexible layouts (see SiBox/ScrollView for a case where the
// equivalent pattern actually broke). Being a RowLayout directly gives a
// correct, non-circular implicit size for free, computed from the children
// below.

RowLayout {

    id: root

    // Control-size level (see Size), propagated to the labels and available
    // to the concrete control a subclass supplies (e.g. SuLabeledNumberView).
    property int size: Size.regular

    property int indent: 0
    property alias l: leftText.text
    property int lwidth: 0
    property int lspacing: Size.spacing(size)
    property alias r: rightText.text
    property int rspacing: Size.spacing(size)
    property int rwidth: 0
    property int controlWidth: -1
    property int aspacing: Style.smallSpacing
    property bool hide: false
    // Kept for subclasses/callers that want to tint their own background;
    // SuLabeled itself no longer draws one (see note below).
    property bool debug: SulfurSettings.debug

    // Explains the control when the mouse is over it
    property string tooltip: ""

    // The control. SuLabeled determines its width: A flexible control uses the
    // available space. The others are 'controlWidth' wide or, if this isn't
    // set, have their natural width.
    property alias control: controlFrame.data

    default property alias accessories: accessoryContainer.data

    property bool hasFlexControl: controlWidth === -1
    readonly property bool hasAccessories: accessoryContainer.children.length > 0 // accessoryContainer.visible

    // Gates the label(s) and the primary control, but not the accessories
    // (e.g. a help button nested via the default 'accessories' property).
    // Plain Item.enabled cascades to every descendant with no way for a
    // child to opt back in -- Qt Quick computes the effective enabled state
    // as the AND of the whole ancestor chain -- so a caller that disabled
    // this whole control via 'enabled' would take an embedded help button
    // down with it. Use 'controlEnabled' instead of 'enabled' wherever an
    // accessory needs to stay live while the control itself is locked.
    property bool controlEnabled: true

    // Where the text of the right label starts, within this element (e.g. to
    // line up a note beneath a check box with the text of the check box)
    readonly property real rightTextX: rightText.x + rightText.leftPadding

    spacing: 0

    // Only expand to fill a parent layout's extra space when this control
    // actually wants to flex (e.g. a combo box control that should stretch
    // to the available width); otherwise size to natural content, like a
    // plain RowLayout would.
    Layout.fillWidth: hasFlexControl
    Layout.fillHeight: false

    //
    // Tooltip
    //

    HoverHandler {

        id: hoverHandler
        enabled: root.tooltip !== ""
    }

    // Only created if needed, because most elements have no tooltip
    Loader {

        visible: false
        active: root.tooltip !== ""

        sourceComponent: SuToolTip {

            parent: root
            text: root.tooltip
            timeout: -1
            visible: hoverHandler.hovered
        }
    }

    //
    // Indent
    //

    Item {

        Layout.preferredWidth: root.indent
        Layout.fillWidth: false
        visible: root.indent > 0
    }

    //
    // Left label
    //

    SuLabel {

        id: leftText
        size: root.size
        visible: text !== "" || lwidth > 0
        enabled: root.controlEnabled
        text: ""
        horizontalAlignment: Text.AlignRight
        Layout.preferredWidth: root.lwidth === 0 ? leftText.implicitWidth : root.lwidth
        Layout.alignment: Qt.AlignVCenter
        rightPadding: root.lspacing

        DebugRect { }
    }

    //
    // Control element
    //

    RowLayout {

        id: controlContainer
        Layout.margins: 0
        Layout.fillWidth: true
        Layout.alignment: Qt.AlignVCenter
        spacing: 0
        opacity: root.hide ? 0 : 1
        enabled: root.controlEnabled

        RowLayout {

            id: controlFrame
            spacing: 0
            Layout.fillWidth: root.hasFlexControl
            Layout.preferredWidth: root.controlWidth
            Layout.minimumWidth: root.hasFlexControl ? 40 : root.controlWidth
            Layout.maximumWidth: root.hasFlexControl ? 9999 : root.controlWidth
        }
    }

    //
    // Right label
    //

    SuLabel {

        id: rightText
        size: root.size
        visible: text !== ""
        enabled: root.controlEnabled
        text: ""
        Layout.preferredWidth: root.rwidth === 0 ? rightText.implicitWidth : root.rwidth
        Layout.alignment: Qt.AlignVCenter
        leftPadding: root.rspacing

        DebugRect { }
    }

    //
    // Attachments
    //

    RowLayout {

        id: accessoryContainer
        visible: root.hasAccessories
        Layout.fillWidth: !hasFlexControl
        Layout.alignment: Qt.AlignVCenter
        Layout.leftMargin: root.aspacing
        spacing: Style.smallSpacing
        clip: true
    }
}
