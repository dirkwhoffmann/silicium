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
#include "ControlPort.h"
#include "Atari.h"

namespace tiara {

ControlPort::ControlPort(Atari &ref, isize id) : SubComponent(ref, id)
{
    assert(id == PORT_1 || id == PORT_2);

    subComponents = std::vector<CoreComponent *> {

        &joystick,
        &paddle,
        &keypad
    };
}

void
ControlPort::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::Config) {

        dumpConfig(os);
    }

    if (category == Category::State) {

        os << tab("Port Nr");
        os << dec(objid) << std::endl;
        os << tab("Connected device");
        os << ControlPortDeviceEnum::key(config.device) << std::endl;
    }
}

i64
ControlPort::getOption(Opt option) const
{
    switch (option) {

        case Opt::PORT_DEVICE:      return i64(config.device);
        case Opt::PORT_AUTO_DETECT: return i64(config.autoDetect);

        default:
            fatalError;
    }
}

void
ControlPort::checkOption(Opt opt, i64 value)
{
    switch (opt) {

        case Opt::PORT_DEVICE:

            if (!ControlPortDeviceEnum::isValid(value)) {
                throw CoreError(CoreError::OPT_INV_ARG, ControlPortDeviceEnum::keyList());
            }
            return;

        case Opt::PORT_AUTO_DETECT:

            return;

        default:
            throw CoreError(CoreError::OPT_UNSUPPORTED);
    }
}

void
ControlPort::setOption(Opt opt, i64 value)
{
    checkOption(opt, value);

    switch (opt) {

        case Opt::PORT_DEVICE:

            config.device = ControlPortDevice(value);
            update();
            msgQueue.put(Msg::PORT_DEVICE, objid, value);
            return;

        case Opt::PORT_AUTO_DETECT:

            config.autoDetect = bool(value);
            return;

        default:
            fatalError;
    }
}

}
