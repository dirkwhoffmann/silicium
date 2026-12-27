import QtQuick
import QtQuick.Controls
import Sulfur

// A combo box with an editable text field. Built on ComboBox's own editable mode
// rather than a separate TextField + Button pair, so the usual combo box
// keyboard/mouse behavior (arrow keys, clicking the indicator to open the
// popup, Enter to accept) comes for free.
SuComboBox {

    id: root

    editable: true
    rightPadding: indicatorWidth + Style.smallSpacing
    separatorColor: insetBorder

    // Forwarded to the inner TextField -- ComboBox itself has no
    // placeholderText property, only TextField does.
    property alias placeholderText: input.placeholderText

    // ComboBox itself has no editingFinished signal (only accepted, fired on
    // Enter); forwarded here from the inner TextField so losing focus after
    // a typed-but-not-submitted edit is still observable.
    signal editingFinished()

    // A click within this control's bounds can leave activeFocus on the
    // ComboBox itself rather than its contentItem (Control's own StrongFocus
    // click-handling can reclaim it even though the TextField still gets the
    // mouse-drag for selection, which is why selecting/copying text works
    // but typing doesn't) -- redirect it down to the actual text field
    // whenever that happens.
    onActiveFocusChanged: if (activeFocus) input.forceActiveFocus()

    //
    // Content (editable text field)
    //

    // One-way bound to editText, matching Qt Quick Controls' own Basic-style
    // ComboBox.qml template for editable mode: ComboBox recognizes a
    // TextInput-derived contentItem and wires user edits back into editText,
    // plus Enter/focus-out into accepted()/editingFinished(), on its own.
    contentItem: TextField {

        id: input
        text: root.editText
        font: root.font

        /* ComboBox carries a 'validator' of its own, but nothing applies it
         * to a contentItem the style did not supply -- the stock styles bind
         * it here, in their own ComboBox.qml, exactly like this. Without the
         * line the property would sit on the control doing nothing.
         */
        validator: root.validator
        color: root.enabled ? root.primary : root.disabled
        verticalAlignment: Text.AlignVCenter
        leftPadding: 0
        rightPadding: 0
        topPadding: 0
        bottomPadding: 0
        selectByMouse: true
        background: null

        onTextEdited: root.editText = text
        onEditingFinished: root.editingFinished()
    }
}
