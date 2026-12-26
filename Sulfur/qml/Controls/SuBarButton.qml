import QtQuick
import Sulfur

SuBarItem {

    id: control

    property string tooltip: text

    SuToolTip {

        text: control.tooltip
    }
}
