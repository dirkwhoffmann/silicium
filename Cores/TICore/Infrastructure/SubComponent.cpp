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
#include "SubComponent.h"
#include "Emulator.h"

namespace tiara {

References::References(Atari& ref) :

atari(ref),
audioPort(ref.audioPort),
cartPort(ref.cartPort),
port1(ref.port1),
port2(ref.port2),
cpu(ref.cpu),
host(ref.host),
logicAnalyzer(ref.logicAnalyzer),
mem(ref.mem),
monitor(ref.monitor),
msgQueue(ref.msgQueue),
regressionTester(ref.regressionTester),
pia(ref.pia),
retroShell(ref.retroShell),
rshShell(ref.rshShell),
rpcShell(ref.rpcShell),
remoteManager(ref.remoteManager),
tia(ref.tia),
videoPort(ref.videoPort)
{

};

SubComponent::SubComponent(Atari& ref) : ConfigurableComponent(ref.emulator), References(ref) { };
SubComponent::SubComponent(Atari& ref, isize id) : ConfigurableComponent(ref.emulator, id), References(ref) { };

bool
SubComponent::isRunAheadInstance() const
{
    return atari.isRunAheadInstance();
}

string
SubComponent::prefix(long level, const std::source_location &loc) const
{
    return atari.prefix(level, loc);
}

}
