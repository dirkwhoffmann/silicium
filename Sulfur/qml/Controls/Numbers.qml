// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

pragma Singleton

import QtQuick

// Helpers for numbers typed by the user
QtObject {

    /* Converts a text to a number. The prefixes "0x" and "$" always mean
     * hexadecimal. All other texts are read in the given base. The result is
     * NaN if the text is not a number.
     */
    function parse(text, base) {

        const s = text.trim()
        if (s.startsWith("0x") || s.startsWith("0X")) return parseInt(s.slice(2), 16)
        if (s.startsWith("$")) return parseInt(s.slice(1), 16)
        return parseInt(s, base)
    }
}
