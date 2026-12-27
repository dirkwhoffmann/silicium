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
import Sulfur

PrefPage {

    id: root
    readonly property int labelWidth: 100
    readonly property int comboWidth: 72

    //
    // Toolbar
    //

    // No burger menu: this page is a widget showcase and owns no preferences,
    // so there is nothing to restore.
    toolbar: PrefToolbar {

        backdrop: root.backgroundItem

        heading: "Playground"

        HSpacer { }
    }

    component HelpWrapper : ColumnLayout {

        spacing: 0
        width: parent.width
    }

    PrefGrid {

        id: grid
        columnWidth: width / 2

        //
        // Section 1
        //

        ConfigSection {

            header: "FIXED WIDTH"

            SuLabeledComboBox {
                label: "Lorem:"
                labelWidth: root.labelWidth
                controlWidth: root.comboWidth
                model: ["Item 1", "Item 2", "Item 3"]
            }

            SuLabeledComboBox {
                labelWidth: root.labelWidth
                suffix: "Ipsum"
                controlWidth: root.comboWidth
                model: ["Item 1", "Item 2", "Item 3"]
            }

            SuLabeledComboBox {
                label: "Lorem:"
                labelWidth: root.labelWidth
                suffix: "Ipsum"
                controlWidth: root.comboWidth
                model: ["Item 1", "Item 2", "Item 3"]
            }

            SuLabeledComboBox {
                label: "Lorem:"
                labelWidth: root.labelWidth
                controlWidth: root.comboWidth
                model: ["Item 1", "Item 2", "Item 3"]

                SuHelpButton {}
            }

            SuLabeledComboBox {
                labelWidth: root.labelWidth
                suffix: "Ipsum"
                controlWidth: root.comboWidth
                model: ["Item 1", "Item 2", "Item 3"]

                SuHelpButton {}
            }

            SuLabeledComboBox {
                label: "Lorem:"
                labelWidth: root.labelWidth
                suffix: "Ipsum"
                controlWidth: root.comboWidth
                model: ["Item 1", "Item 2", "Item 3"]

                SuHelpButton {}
            }

            SuLabeledComboBox {
                label: "Lorem:"
                labelWidth: root.labelWidth
                controlWidth: root.comboWidth
                model: ["Item 1", "Item 2", "Item 3"]

                SuHelpButton {
                }
            }

            SuLabeledComboBox {
                labelWidth: root.labelWidth
                suffix: "Ipsum"
                controlWidth: root.comboWidth
                model: ["Item 1", "Item 2", "Item 3"]

                SuHelpButton {
                }
            }

            SuLabeledComboBox {
                label: "Lorem:"
                labelWidth: root.labelWidth
                suffix: "Ipsum"
                controlWidth: root.comboWidth
                model: ["Item 1", "Item 2", "Item 3"]

                SuHelpButton {
                }
            }
        }

        //
        // Section 2
        //

        ConfigSection {

            header: "FLEX WIDTH"

            SuLabeledComboBox {
                label: "Lorem:"
                labelWidth: root.labelWidth
                model: ["Item 1", "Item 2", "Item 3"]
            }

            SuLabeledComboBox {
                labelWidth: root.labelWidth
                suffix: "Ipsum"
                model: ["Item 1", "Item 2", "Item 3"]
            }

            SuLabeledComboBox {
                label: "Lorem:"
                labelWidth: root.labelWidth
                suffix: "Ipsum"
                model: ["Item 1", "Item 2", "Item 3"]
            }

            SuLabeledComboBox {
                label: "Lorem:"
                labelWidth: root.labelWidth
                model: ["Item 1", "Item 2", "Item 3"]

                SuHelpButton {}
            }

            SuLabeledComboBox {
                labelWidth: root.labelWidth
                suffix: "Ipsum"
                model: ["Item 1", "Item 2", "Item 3"]

                SuHelpButton {}
            }

            SuLabeledComboBox {
                label: "Lorem:"
                labelWidth: root.labelWidth
                suffix: "Ipsum"
                model: ["Item 1", "Item 2", "Item 3"]

                SuHelpButton {}
            }

            SuLabeledComboBox {
                label: "Lorem:"
                labelWidth: root.labelWidth
                model: ["Item 1", "Item 2", "Item 3"]

                SuHelpButton {
                }
            }

            SuLabeledComboBox {
                labelWidth: root.labelWidth
                suffix: "Ipsum"
                model: ["Item 1", "Item 2", "Item 3"]

                SuHelpButton {
                }
            }

            SuLabeledComboBox {
                label: "Lorem:"
                labelWidth: root.labelWidth
                suffix: "Ipsum"
                model: ["Item 1", "Item 2", "Item 3"]

                SuHelpButton {
                }
            }
        }

        //
        // Section 3
        //

        ConfigSection {

            header: "FIXED WIDTH + ATTACHMENTS"

            SuLabeledComboBox {
                labelWidth: root.labelWidth
                label: "Lorem: "
                controlWidth: root.comboWidth
                model: ["Item 1", "Item 2", "Item 3"]

                SuLabeledCheckBox {
                    label: "A"
                }
            }

            SuLabeledComboBox {
                labelWidth: root.labelWidth
                controlWidth: root.comboWidth
                model: ["Item 1", "Item 2", "Item 3"]

                SuLabeledCheckBox {
                    suffix: "B"
                }
            }

            SuLabeledComboBox {
                labelWidth: root.labelWidth
                controlWidth: root.comboWidth
                model: ["Item 1", "Item 2", "Item 3"]

                SuLabeledCheckBox {
                    label: "A"
                    suffix: "B"
                }
            }

            SuLabeledComboBox {
                labelWidth: root.labelWidth
                label: "Lorem: "
                controlWidth: root.comboWidth
                model: ["Item 1", "Item 2", "Item 3"]

                SuLabeledCheckBox {
                    label: "A"

                    SuHelpButton {
                    }
                }
            }

            SuLabeledComboBox {
                labelWidth: root.labelWidth
                controlWidth: root.comboWidth
                model: ["Item 1", "Item 2", "Item 3"]

                SuLabeledCheckBox {
                    suffix: "B"

                    SuHelpButton {
                    }
                }
            }

            SuLabeledComboBox {
                labelWidth: root.labelWidth
                controlWidth: root.comboWidth
                model: ["Item 1", "Item 2", "Item 3"]

                SuLabeledCheckBox {
                    label: "A"
                    suffix: "B"

                    SuHelpButton {
                    }
                }
            }
        }

        //
        // Section 4
        //

        ConfigSection {

            header: "FLEX WIDTH + ATTACHMENTS"

            SuLabeledComboBox {
                labelWidth: root.labelWidth
                label: "Lorem: "
                model: ["Item 1", "Item 2", "Item 3"]

                SuLabeledCheckBox {
                    label: "A"
                }
            }

            SuLabeledComboBox {
                labelWidth: root.labelWidth
                model: ["Item 1", "Item 2", "Item 3"]

                SuLabeledCheckBox {
                    suffix: "B"
                }
            }

            SuLabeledComboBox {
                labelWidth: root.labelWidth
                model: ["Item 1", "Item 2", "Item 3"]

                SuLabeledCheckBox {
                    label: "A"
                    suffix: "B"
                }
            }

            SuLabeledComboBox {
                labelWidth: root.labelWidth
                label: "Lorem: "
                model: ["Item 1", "Item 2", "Item 3"]

                SuLabeledCheckBox {
                    label: "A"

                    SuHelpButton {
                    }
                }
            }

            SuLabeledComboBox {
                labelWidth: root.labelWidth
                model: ["Item 1", "Item 2", "Item 3"]

                SuLabeledCheckBox {
                    suffix: "B"

                    SuHelpButton {
                    }
                }
            }

            SuLabeledComboBox {
                labelWidth: root.labelWidth
                model: ["Item 1", "Item 2", "Item 3"]

                SuLabeledCheckBox {
                    label: "A"
                    suffix: "B"

                    SuHelpButton {
                    }
                }
            }
        }
    }
}
