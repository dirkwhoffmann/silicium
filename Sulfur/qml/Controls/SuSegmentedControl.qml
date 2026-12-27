import QtQuick
import QtQuick.Controls
import Sulfur

// A macOS-style segmented control: a single frame (the one of SuButton) split
// into clickable segments by thin dividers, with the selected segment
// highlighted in the accent color.
//
// Driven by a plain list model plus a currentIndex, so one instance covers any
// number of segments:
//
//   SuSegmentedControl {
//       model: [qsTr("CIA 1"), qsTr("CIA 2")]
//       currentIndex: cia.selectedCia
//       onActivated: (index) => cia.selectedCia = index
//   }
//
// An entry is either a caption string or an object with these optional keys:
//
//   text      caption (used when no icon is given)
//   symbol    icon from the Material symbols font
//   phosphor  icon from the Phosphor font
//   awesome   icon from the Awesome font
//   rotate    icon rotation in degrees
//   action    an Action: triggered on click; its enabled state is followed
//             and its text is the default tooltip
//   tooltip   tooltip text
//   enabled   false disables the segment (default true)
//
//   model: [ { symbol: "info", tooltip: qsTr("Show Info") },
//            { phosphor: "clipboard", tooltip: qsTr("Open Logger"), enabled: ok } ]
//
// currentIndex may be -1 (nothing selected). Clicks never change it; the
// caller decides how to react, e.g. deselecting on a second click.
//
// Its look doesn't depend on the toolbar style. Use SuBarGroup in toolbars.
//
SuBezel {

    id: root

    // Segment captions
    property var model: []

    // Index of the selected segment (owned by the caller)
    property int currentIndex: 0

    // Minimum width of a single segment (useful for one-character captions so
    // they don't collapse to nothing)
    property int minSegmentWidth: 28

    // Fixed width for every segment, overriding each segment's natural
    // width (driven by the label or, for icons, by the height). 0 keeps the default per-segment sizing.
    property int segmentWidth: 0

    // Control-size level (see Size)
    property int size: Size.regular

    // Emitted when a segment is clicked. The caller updates currentIndex.
    signal activated(int index)

    readonly property int count: model ? model.length : 0

    implicitHeight: Size.controlHeight(size)
    implicitWidth: row.implicitWidth

    //
    // Segments
    //

    Row {

        id: row
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom

        Repeater {

            model: root.model

            delegate: AbstractButton {

                id: seg

                required property int index
                required property var modelData

                // Entry normalized to an object
                readonly property var entry: typeof modelData === "string"
                    ? { text: modelData } : (modelData ?? {})
                readonly property string symbol: entry.symbol ?? ""
                readonly property string phosphor: entry.phosphor ?? ""
                readonly property string awesome: entry.awesome ?? ""
                readonly property bool hasIcon: symbol !== "" || phosphor !== "" || awesome !== ""

                readonly property bool selected: root.currentIndex === index
                readonly property bool isFirst: index === 0
                readonly property bool isLast: index === root.count - 1

                height: row.height
                action: entry.action ?? null
                enabled: (entry.enabled ?? true) && (entry.action ? entry.action.enabled : true)
                leftPadding: hasIcon ? 0 : [8, 10, 12, 14, 16][root.size]
                rightPadding: leftPadding

                // Segments with an icon are as wide as a SuButton with an icon
                implicitWidth: root.segmentWidth > 0
                    ? root.segmentWidth
                    : Math.max(hasIcon ? root.implicitHeight + 8
                                       : label.implicitWidth + leftPadding + rightPadding, root.minSegmentWidth)

                onClicked: root.activated(index)

                SuToolTip {
                    text: seg.entry.tooltip ?? seg.entry.action?.text ?? ""
                }

                background: SuSegment {

                    selected: seg.selected
                    down: seg.down
                    first: seg.isFirst
                    last: seg.isLast
                    nextSelected: root.currentIndex === seg.index + 1
                }

                contentItem: SuText {
                    id: label
                    text: seg.hasIcon ? Fonts.iconText(seg.symbol, seg.phosphor, seg.awesome)
                                      : (seg.entry.text ?? "")
                    font.family: seg.hasIcon ? Fonts.iconFamily(seg.symbol, seg.phosphor, seg.awesome)
                                             : Fonts.main
                    font.pixelSize: seg.hasIcon ? Size.fontSize(root.size) + 6 : Size.fontSize(root.size)
                    rotation: seg.entry.rotate ?? 0
                    opacity: seg.enabled ? 1 : 0.4
                    color: seg.selected ? Palette.accentText : Palette.primary
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }
    }
}
