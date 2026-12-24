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

#include "ConfigurableComponent.h"

namespace tiara {

class References {

public:

    class Atari &atari;
    class AudioPort &audioPort;
    class CartPort &cartPort;
    class ControlPort &port1;
    class ControlPort &port2;
    class CPU &cpu;
    class Host &host;
    class LogicAnalyzer &logicAnalyzer;
    class Memory &mem;
    class Monitor &monitor;
    class MsgQueue &msgQueue;
    class RegressionTester &regressionTester;
    class PIA &pia;
    class RetroShell &retroShell;
    class RetroShell &rshShell;
    class RetroShell &rpcShell;
    class RemoteManager &remoteManager;
    class TIA &tia;
    class VideoPort &videoPort;

public:

    References(Atari& ref);
};

class SubComponent : public ConfigurableComponent, public References {

public:

    SubComponent(Atari& ref);
    SubComponent(Atari& ref, isize id);

    bool isRunAheadInstance() const;
    string prefix(long, const std::source_location &) const override;
};

}
