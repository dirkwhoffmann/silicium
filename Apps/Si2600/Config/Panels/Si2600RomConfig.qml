// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import Silicium.Assets
import Silicium.Controllers
import Sulfur

SettingsPage {

    id: root

    readonly property Si2600Controller controller: Si2600Controller
    readonly property var cc: controller.configController

    FileDialog {

        id: cartridgeDialog
        title: "Select a Cartridge"
        nameFilters: ["Cartridge images (*.a26 *.bin *.zip)", "All files (*)"]
        onAccepted: root.loadCartridge(selectedFile)
    }

    SiArchiveDialog {

        id: archiveDialog
        parent: Overlay.overlay
    }

    function loadCartridge(url) {

        archiveDialog.choose(url, controller.media.cartridgeSuffixes, (medium) => cc.loadCartridge(medium))
    }

    toolbar: ConfigToolbar {

        heading: "ROM Settings"

        menuContent: [
            SuMenuItem {
                text: "Install test cartridge"
                onTriggered: cc.installTestCartridge()
            }
        ]

        HSpacer { }

        ConfigLock {
            onClicked: controller.powerOnOrOff()
        }
    }

    ColumnLayout {

        Layout.alignment: Qt.AlignHCenter
        spacing: 0

        SuText {
            text: "To attach a cartridge, drag an image file onto the cartridge icon, or click the icon to select a file."
            Layout.alignment: Qt.AlignHCenter
            color: Palette.secondary
        }
        SuText {
            text: "Original Roms are protected by copyright. Please obey legal regulations."
            Layout.alignment: Qt.AlignHCenter
            color: Palette.secondary
        }
    }

    VSpacer { size: Style.largeSpacing }

    RowLayout {

        Layout.fillWidth: true
        Layout.leftMargin: Style.largeSpacing
        Layout.rightMargin: Style.largeSpacing
        spacing: Style.largeSpacing

        //
        // Cartridge
        //

        SiImageDropView {

            id: dropView
            Layout.preferredWidth: 220
            Layout.preferredHeight: 260

            source: Assets.iconUrl(cc.hasCartridge ? Assets.Cart2600 : Assets.CartEmpty)
            // source: Assets.iconUrl(cc.hasCartridge ? Assets.Cart2600 : Assets.CartEmpty)
            // dragSource: Assets.iconUrl(Assets.CartDrop)
            imageRadius: 7

            acceptUrls: (urls) => cc.isCartridge(urls[0])
            onUrlsDropped: (urls) => root.loadCartridge(urls[0])
            onClicked: cartridgeDialog.open()
        }

        //
        // Description
        //

        ColumnLayout {

            Layout.fillWidth: true
            Layout.fillHeight: false
            Layout.preferredHeight: dropView.Layout.preferredHeight
            spacing: Style.smallTextSpacing

            SuLabeledComboBox {

                Layout.fillWidth: true

                // "None" removes the cartridge (same as the delete button
                // below). The rest are the cartridges of the user's library
                model: ["None"].concat(cc.availableCartridges)
                currentIndex: -1
                displayText: cc.hasCartridge ? cc.cartTitle : "None"

                onActivated: (index) => {
                    if (index === 0) cc.deleteCartridge()
                    else cc.installCartridge(index - 1)
                }
            }

            VSpacer { size: Style.smallSpacing }

            SuText {

                Layout.fillWidth: true
                text: cc.hasCartridge ? cc.cartVendor : "Cartridge"
                color: Palette.primary
                wrapMode: Text.Wrap
            }

            SuText {

                Layout.fillWidth: true
                text: cc.cartNumber
                visible: text !== ""
                color: Palette.secondary
                wrapMode: Text.Wrap
            }

            VSpacer { size: Style.smallSpacing }

            SuSymbolButton {

                symbol: "delete"
                visible: cc.hasCartridge
                onClicked: cc.deleteCartridge()
            }

            VSpacer { }

            SuText {

                Layout.fillWidth: true
                text: cc.cartType
                color: Palette.tertiary
            }
        }
    }

    VSpacer { }
}
