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
import Silicium.Controllers
import Sulfur

//
// Generic chrome for an inspector window: size and the toolbar (see
// Si2600InspectorToolbar, a port of the old Swift-based emulator's
// InspectorToolbar).
//
// Not used directly -- Si2600CPUPanel, Si2600TIAPanel, and others use this as
// their root type and supply the panel-specific bits: a title, the
// sub-controller this window's content is backed by (currentController,
// activated/deactivated as the window shows/hides), and the content itself,
// declared as a plain child item. ApplicationWindow's own default content
// property (contentData) parents that child into its contentItem, so no
// custom plumbing is needed for that part.
//

SiWindow {

    id: root

    readonly property Si2600Controller controller: Si2600Controller

    // The main window's shared action set (Si2600Window.actions), forwarded
    // to the toolbar so its buttons trigger the same actions as the main
    // toolbar/menu rather than duplicating their logic.
    required property Si2600Actions actions

    // Set by the specialized window to the sub-controller its content panel
    // samples, so this base window can activate/deactivate it as it's
    // shown/hidden without either subtype needing to repeat that wiring.
    required property var currentController

    // A line of text shown in the toolbar (see the toolbar's 'info')
    property string toolbarInfo: ""

    onVisibleChanged: currentController.active = visible
    Component.onCompleted: currentController.active = visible

    visible: false
    width: 880
    height: 440 + titleBarInset
    minimumWidth: 640
    minimumHeight: 320 + titleBarInset

    toolbar: Si2600InspectorToolbar {

        actions: root.actions
        inspectorController: root.currentController
        info: root.toolbarInfo
    }
}
