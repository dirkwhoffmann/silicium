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
import QtQuick.Layouts
import Silicium.Controllers
import Silicium.Preferences
import Sulfur

PrefPage {

    id: root
    readonly property int labelWidth: 100
    readonly property int comboWidth: 220

    component HelpWrapper : ColumnLayout {

        spacing: 0
        width: parent.width
    }

    //
    // Toolbar
    //

    toolbar: PrefToolbar {

        backdrop: root.backgroundItem

        heading: "General Settings"
        menuContent: [
            SuMenuItem {
                text: "Restore factory defaults..."
                onTriggered: Preferences.resetGeneralSettings()
            }
        ]

        HSpacer { }
    }

    //
    // Main
    //

    PrefSection {

        header: "MACHINE LIBRARY"

        HelpWrapper {

            SuLabeledComboBox {

                id: vmSortMode
                Layout.fillWidth: true
                label: "Sort by:"
                labelWidth: root.labelWidth
                controlWidth: root.comboWidth
                currentIndex: Preferences.vmSortMode
                onCurrentIndexChanged: Preferences.vmSortMode = currentIndex;
                model: [
                    "Name",
                    "Created",
                    "Modified",
                    "Platform, Name",
                    "Platform, Created",
                    "Platform, Modified"
                ]

                SuHelpButton {

                    id: vmSortModeHelp
                    checkable: true
                }

                HSpacer { }
            }

            HelpBox {

                visibleTarget: vmSortModeHelp.checked
                text: "Controls the order in which virtual machines are listed in the sidebar."
            }
        }

        HelpWrapper {

            SuLabeledCheckBox {

                id: hideShowcases
                suffix: "Hide preinstalled machines"
                labelWidth: root.labelWidth

                SuHelpButton {

                    id: hideShowcasesHelp
                    checkable: true
                }

                HSpacer { }

                checked: Preferences.hideShowcases
                onCheckedChanged: Preferences.hideShowcases = checked
            }

            HelpBox {

                visibleTarget: hideShowcasesHelp.checked
                text: "The emulator comes with a number of preinstalled machines. Check this option to hide them from your sidebar."
            }
        }
    }

    PrefSection {

        header: "SNAPSHOT LIBRARY"

        HelpWrapper {

            SuLabeledNumberInput {

                id: maxSnapshots
                label: "Capacity:"
                suffix: "snapshots"
                labelWidth: root.labelWidth
                controlWidth: 64

                SuHelpButton {

                    id: maxSnapshotsHelp
                    checkable: true
                }

                HSpacer { }

                value: Preferences.maxSnapshots
                onValueEdited: (value) => Preferences.maxSnapshots = value
            }

            HelpBox {

                visibleTarget: maxSnapshotsHelp.checked
                text: "This value specifies the maximum number of snapshots to retain. When the limit is exceeded, the oldest snapshot is either deleted automatically or removed after user confirmation, depending on the auto-deletion setting. Snapshots taken on hibernation always evict the oldest entry without asking."
            }
        }

        HelpWrapper {

            SuLabeledCheckBox {

                id: autoDeleteSnapshots
                suffix: "Auto-delete oldest snapshot"
                labelWidth: root.labelWidth

                SuHelpButton {

                    id: autoDeleteSnapshotsHelp
                    checkable: true
                }

                HSpacer { }

                checked: Preferences.autoDeleteSnapshots
                onCheckedChanged: Preferences.autoDeleteSnapshots = checked
            }

            HelpBox {

                visibleTarget: autoDeleteSnapshotsHelp.checked
                text: "When the snapshot capacity above is exceeded, the oldest snapshot is deleted automatically. If unchecked, you are asked for confirmation before it is removed."
            }
        }
    }

    PrefSection {

        header: "HIBERNATION"

        HelpWrapper {

            SuLabeledCheckBox {

                id: hibernateSnapshot
                labelWidth: root.labelWidth
                suffix: "Save snapshot"

                SuHelpButton {

                    id: hibernateSnapshotHelp
                    checkable: true
                }

                HSpacer { }

                checked: Preferences.hibernateSnapshot
                onCheckedChanged: Preferences.hibernateSnapshot = checked
            }

            HelpBox {

                visibleTarget: hibernateSnapshotHelp.checked
                text: "Takes a snapshot of the running machine when its window closes, so the emulation can resume exactly where it left off next time you open it."
            }
        }

        HelpWrapper {

            SuLabeledCheckBox {

                id: hibernateWorkspace
                labelWidth: root.labelWidth
                suffix: "Save workspace"

                SuHelpButton {

                    id: hibernateWorkspaceHelp
                    checkable: true
                }

                HSpacer { }

                checked: Preferences.hibernateWorkspace
                onCheckedChanged: Preferences.hibernateWorkspace = checked
            }

            HelpBox {

                visibleTarget: hibernateWorkspaceHelp.checked
                text: "Saves the current workspace (such as mounted media and peripheral configuration) when the machine's window closes, so it is restored automatically the next time the machine is opened."
            }
        }

        HelpWrapper {

            SuLabeledCheckBox {

                id: showHibernationDialog
                labelWidth: root.labelWidth
                suffix: "Ask the user for confirmation"

                SuHelpButton {

                    id: showHibernationDialogHelp
                    checkable: true
                }

                HSpacer { }

                checked: Preferences.showHibernationDialog
                onCheckedChanged: Preferences.showHibernationDialog = checked
            }

            HelpBox {

                visibleTarget: showHibernationDialogHelp.checked
                text: "Shows a confirmation dialog when closing a machine's window, letting you choose whether to save a snapshot and/or the workspace for that occasion. If unchecked, the two options above are applied automatically without asking."
            }
        }
    }

    PrefSection {

        header: "WORKFLOW"

        HelpWrapper {

            SuLabeledCheckBox {

                id: ejectWithoutAsking
                label: "Media:"
                labelWidth: root.labelWidth
                suffix: "Eject unsaved media without asking"

                SuHelpButton {

                    id: ejectWithoutAskingHelp
                    checkable: true
                }

                HSpacer { }

                checked: Preferences.ejectWithoutAsking
                onCheckedChanged: Preferences.ejectWithoutAsking = checked
            }

            HelpBox {

                visibleTarget: ejectWithoutAskingHelp.checked
                text: "Ejects disks and other removable media with unsaved changes immediately. If unchecked, you are asked for confirmation before any unsaved media is ejected."
            }
        }

        HelpWrapper {

            SuLabeledCheckBox {

                id: pauseWhileInBackground
                label: "Activity:"
                labelWidth: root.labelWidth
                suffix: "Pause emulation in background"

                SuHelpButton {

                    id: pauseWhileInBackgroundHelp
                    checkable: true
                }

                HSpacer { }

                checked: Preferences.pauseWhileInBackground
                onCheckedChanged: Preferences.pauseWhileInBackground = checked
            }

            HelpBox {

                visibleTarget: pauseWhileInBackgroundHelp.checked
                text: "Pauses emulation automatically whenever the machine's window loses focus or is minimized, and resumes it when the window becomes active again."
            }
        }

        HelpWrapper {

            SuLabeledCheckBox {

                id: preventSleep
                label: "Sleep:"
                labelWidth: root.labelWidth
                suffix: "Prevent the Mac from sleeping while running"

                SuHelpButton {

                    id: preventSleepHelp
                    checkable: true
                }

                HSpacer { }

                checked: Preferences.preventSleepWhileRunning
                onCheckedChanged: Preferences.preventSleepWhileRunning = checked
            }

            HelpBox {

                visibleTarget: preventSleepHelp.checked
                text: "Keeps the machine awake while the emulator is running. The machine is free to sleep whenever the emulator is paused, powered off, or closed."
            }
        }
    }
}
