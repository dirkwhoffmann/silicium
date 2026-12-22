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
#include "RegressionTester.h"

namespace tiara {

void
RegressionTester::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::Config) {

        dumpConfig(os);
    }
}

i64
RegressionTester::getOption(Opt option) const
{
    switch (option) {

        case Opt::DBG_WATCHDOG:      return (i64)config.watchdog;

        default:
            fatalError;
    }
}

void
RegressionTester::checkOption(Opt opt, i64 value)
{
    switch (opt) {

        case Opt::DBG_WATCHDOG:

            return;

        default:
            throw CoreError(CoreError::OPT_UNSUPPORTED);
    }
}

void
RegressionTester::setOption(Opt opt, i64 value)
{
    checkOption(opt, value);

    switch (opt) {

        case Opt::DBG_WATCHDOG:

            config.watchdog = value;
            setWatchdog(config.watchdog);
            return;

        default:
            fatalError;
    }
}

}
