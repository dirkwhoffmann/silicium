// -----------------------------------------------------------------------------
// This file is part of Tiara
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// This FILE is dual-licensed. You are free to choose between:
//
//     - The GNU General Public License v3 (or any later version)
//     - The Mozilla Public License v2
//
// SPDX-License-Identifier: GPL-3.0-or-later OR MPL-2.0
// -----------------------------------------------------------------------------

#pragma once

#include "BasicTypes.h"

namespace tiara {

/// Supported media file types
enum class FileType : long
{
    UNKNOWN,
    SNAPSHOT,
    SCRIPT,
    CART
};

struct FileTypeEnum : utl::Reflectable<FileTypeEnum, FileType> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(FileType::CART);

    static const char *_key(FileType value)
    {
        switch (value) {

            case FileType::UNKNOWN:    return "UNKNOWN";
            case FileType::SNAPSHOT:   return "SNAPSHOT";
            case FileType::SCRIPT:     return "SCRIPT";
            case FileType::CART:       return "CART";
        }
        return "???";
    }

    static const char *help(FileType value)
    {
        return "";
    }
};

}
