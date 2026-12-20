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

#include "tiaraconfig.h"
#include "Memory.h"
#include "Atari.h"

namespace tiara {

void
Memory::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::State) {

        // Summarize adjacent segments that belong to the same component
        for (isize i = 0, j; i < 0x2000; i = j) {

            auto type = decode(u16(i));
            for (j = i; j < 0x2000 && decode(u16(j)) == type; j += 0x80) { }

            os << tab(MemTypeEnum::key(type));
            os << hex(u16(i)) << " - " << hex(u16(j - 1)) << std::endl;
        }
    }
}

MemInfo
Memory::cacheInfo() const
{
    MemInfo result = { };

    {   SYNCHRONIZED

        for (isize i = 0; i < 64; i++) result.source[i] = decode(u16(i << 7));
    }

    return result;
}

i64
Memory::getOption(Opt opt) const
{
    switch (opt) {

        case Opt::MEM_HEATMAP:  return config.heatmap;

        default:
            fatalError;
    }
}

void
Memory::checkOption(Opt opt, i64 value)
{
    switch (opt) {

        case Opt::MEM_HEATMAP:

            return;

        default:
            throw CoreError(CoreError::OPT_UNSUPPORTED);
    }
}

void
Memory::setOption(Opt opt, i64 value)
{
    checkOption(opt, value);

    switch (opt) {

        case Opt::MEM_HEATMAP:

            config.heatmap = bool(value);
            return;

        default:
            fatalError;
    }
}

}
