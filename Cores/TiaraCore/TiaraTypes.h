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

// Infrastructure
#include "Infrastructure/EmulatorTypes.h"
#include "Infrastructure/CmdQueueTypes.h"
#include "Infrastructure/CoreObjectTypes.h"
#include "Infrastructure/CoreComponentTypes.h"
#include "Infrastructure/HostTypes.h"
#include "Infrastructure/MsgQueueTypes.h"
#include "Infrastructure/OptionTypes.h"
#include "Infrastructure/ThreadTypes.h"

// Components
#include "Components/AtariTypes.h"
#include "Components/CPU/CPUTypes.h"
#include "Components/Memory/MemoryTypes.h"
#include "Components/PIA/PIATypes.h"
#include "Components/TIA/TIATypes.h"
#include "Components/TIA/XRay/XRayTypes.h"

// Ports
#include "Ports/AudioPortTypes.h"
#include "Ports/CartPortTypes.h"
#include "Ports/ControlPortTypes.h"
#include "Ports/VideoPortTypes.h"

// Peripherals
#include "Peripherals/Joystick/JoystickTypes.h"
#include "Peripherals/Keypad/KeypadTypes.h"
#include "Peripherals/Monitor/MonitorTypes.h"
#include "Peripherals/Paddle/PaddleTypes.h"

// Media
#include "Media/MediaFileTypes.h"

// Miscellaneous
#include "Misc/LogicAnalyzer/LogicAnalyzerTypes.h"
#include "Misc/RemoteServers/RemoteManagerTypes.h"
#include "Misc/RetroShell/RetroShellTypes.h"
