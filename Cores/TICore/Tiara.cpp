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
#include "Tiara.h"
#include "Emulator.h"
#include "RVMFile.h"

namespace tiara {

Tiara::Tiara() : owner(std::make_unique<Emulator>())
{
    emu = owner.get();

    atari.emu = emu;
    atari.atari = &emu->main;
    mem.emu = emu;
    mem.mem = &emu->main.mem;
    mem.debugger.emu = emu;
    mem.debugger.mem = &emu->main.mem;
    cpu.emu = emu;
    cpu.cpu = &emu->main.cpu;
    cpu.debugger.emu = emu;
    cpu.debugger.cpu = &emu->main.cpu;
    cpu.breakpoints.emu = emu;
    cpu.breakpoints.type = GuardType::BREAKPOINT;
    cpu.breakpoints.guards = &emu->main.cpu.debugger.breakpoints;
    cpu.watchpoints.emu = emu;
    cpu.watchpoints.type = GuardType::WATCHPOINT;
    cpu.watchpoints.guards = &emu->main.cpu.debugger.watchpoints;
    pia.emu = emu;
    pia.pia = &emu->main.pia;
    tia.emu = emu;
    tia.tia = &emu->main.tia;
    audioPort.emu = emu;
    audioPort.audioPort = &emu->main.audioPort;
    videoPort.emu = emu;
    videoPort.videoPort = &emu->main.videoPort;
    shaderSettings.emu = emu;
    shaderSettings.shaderSettings = &emu->main.shaderSettings;
    xray.emu = emu;
    xray.xray = &emu->main.tia.xray;
    logicAnalyzer.emu = emu;
    logicAnalyzer.logicAnalyzer = &emu->main.logicAnalyzer;
    logicAnalyzer.beamtraps.emu = emu;
    logicAnalyzer.beamtraps.type = GuardType::BEAMTRAP;
    logicAnalyzer.beamtraps.guards = &emu->main.tia.beamTraps.getGuards();
    controlPort1.emu = emu;
    controlPort1.controlPort = &emu->main.port1;
    controlPort1.joystick.emu = emu;
    controlPort1.joystick.joystick = &emu->main.port1.joystick;
    controlPort1.paddle.emu = emu;
    controlPort1.paddle.paddle = &emu->main.port1.paddle;
    controlPort2.emu = emu;
    controlPort2.controlPort = &emu->main.port2;
    controlPort2.joystick.emu = emu;
    controlPort2.joystick.joystick = &emu->main.port2.joystick;
    controlPort2.paddle.emu = emu;
    controlPort2.paddle.paddle = &emu->main.port2.paddle;
    cartPort.emu = emu;
    cartPort.cartPort = &emu->main.cartPort;
    remoteManager.emu = emu;
    remoteManager.remoteManager = &emu->main.remoteManager;
    retroShell.emu = emu;
    retroShell.retroShell = &emu->main.retroShell;
    defaults.emu = emu;
    defaults.defaults = &emu->defaults;
}

Tiara::~Tiara()
{
    // A suspended emulator thread cannot be halted, so give up forgotten suspensions
    while (emu->isSuspendedByCurrentThread()) emu->resume();

    halt();
}

string
Tiara::version()
{
    return Atari::version();
}

string
Tiara::snapshotVersion()
{
    return Atari::snapshotVersion();
}

string
Tiara::build()
{
    return Atari::build();
}

void
Tiara::launch(const void *listener, Callback *func)
{
    emu->launch(listener, func);
}

void
Tiara::removeListener()
{
    emu->main.msgQueue.setListener(nullptr, nullptr);
}

bool
Tiara::isLaunched() const
{
    return emu->isLaunched();
}

void
Tiara::halt()
{
    // Nothing to do without a running emulator thread
    if (!emu->isLaunched()) return;

    // A suspended thread cannot process the halt command, so waiting for it would never end
    if (emu->isSuspendedByCurrentThread()) throw CoreError(CoreError::NOT_LAUNCHED, "The emulator thread is suspended by the calling thread.");

    emu->put(Cmd::HALT);
    emu->join();
}

void
Tiara::suspend()
{
    emu->suspend();
}

void
Tiara::resume()
{
    emu->resume();
}

bool
Tiara::isPoweredOn() const
{
    return emu->isPoweredOn();
}

bool
Tiara::isPaused() const
{
    return emu->isPaused();
}

bool
Tiara::isRunning() const
{
    return emu->isRunning();
}

void
Tiara::powerOn()
{
    emu->sendAndWait(Command(Cmd::POWER_ON));
}

void
Tiara::powerOff()
{
    emu->sendAndWait(Command(Cmd::POWER_OFF));
}

void
Tiara::run()
{
    emu->sendAndWait(Command(Cmd::RUN));
}

void
Tiara::pause()
{
    emu->sendAndWait(Command(Cmd::PAUSE));
}

void
Tiara::hardReset()
{
    emu->sendAndWait(Command(Cmd::HARD_RESET));
}

void
Tiara::softReset()
{
    emu->sendAndWait(Command(Cmd::SOFT_RESET));
}

void
Tiara::powerOnAsync()
{
    emu->put(Cmd::POWER_ON);
}

void
Tiara::powerOffAsync()
{
    emu->put(Cmd::POWER_OFF);
}

void
Tiara::runAsync()
{
    emu->put(Cmd::RUN);
}

void
Tiara::pauseAsync()
{
    emu->put(Cmd::PAUSE);
}

void
Tiara::hardResetAsync()
{
    emu->put(Cmd::HARD_RESET);
}

void
Tiara::softResetAsync()
{
    emu->put(Cmd::SOFT_RESET);
}

EmulatorInfo
Tiara::getInfo() const
{
    return emu->cacheInfo();
}

EmulatorMetrics
Tiara::getMetrics() const
{
    return emu->cacheMetrics();
}

bool
Tiara::isWarping() const
{
    return emu->isWarping();
}

void
Tiara::warpOnAsync(isize source)
{
    emu->put(Cmd::WARP_ON, i64(source));
}

void
Tiara::warpOffAsync(isize source)
{
    emu->put(Cmd::WARP_OFF, i64(source));
}

void
Tiara::wakeUp()
{
    emu->wakeUp();
}

i64
Tiara::get(Opt opt, isize objid) const
{
    return emu->get(opt, objid);
}

void
Tiara::set(Opt opt, i64 value)
{
    emu->call([&] { emu->set(opt, value); });
}

void
Tiara::set(Opt opt, i64 value, isize objid)
{
    emu->call([&] { emu->set(opt, value, { objid }); });
}

void
Tiara::set(MonitorPreset monitor)
{
    emu->call([&] { emu->set(monitor); });
}

void
Tiara::set(ProfilePreset profile)
{
    emu->call([&] { emu->set(profile); });
}

OptionList
Tiara::presetOptions(MonitorPreset monitor)
{
    return Atari::presetOptions(monitor);
}

OptionList
Tiara::presetOptions(ProfilePreset profile)
{
    return Atari::presetOptions(profile);
}

i64
Tiara::getDefault(Opt opt, isize objid)
{
    return Emulator::defaults.get(opt, objid);
}

void
Tiara::check(Opt opt, i64 value, isize objid) const
{
    emu->check(opt, value, { objid });
}

void
Tiara::setAsync(Opt opt, i64 value)
{
    emu->put(Cmd::CONFIG_ALL, ConfigCmd { .option = opt, .value = value, .id = 0 });
}

void
Tiara::setAsync(Opt opt, i64 value, isize objid)
{
    emu->put(Cmd::CONFIG, ConfigCmd { .option = opt, .value = value, .id = objid });
}

void
Tiara::attachCartridge(const fs::path &path)
{
    call([&](Atari &atari) { atari.cartPort.attachCartridge(path); });
}

void
Tiara::attachTestCartridge()
{
    call([](Atari &atari) { atari.cartPort.attachTestCartridge(); });
}

void
Tiara::detachCartridge()
{
    emu->sendAndWait(Command(Cmd::CRT_DETACH));
}

CartPortInfo
Tiara::getCartridgeInfo() const
{
    return emu->main.cartPort.info.current();
}

RemoteManagerInfo
Tiara::getServerInfo() const
{
    return emu->main.remoteManager.info.current();
}

bool
Tiara::getSwitch(PanelSwitch s) const
{
    return emu->main.getSwitch(s);
}

void
Tiara::setSwitchAsync(PanelSwitch s, bool value)
{
    emu->put(Command(Cmd::PANEL_SWITCH, i64(s), i64(value)));
}

void
Tiara::joystickAsync(isize port, GamePadAction action)
{
    assert(port == PORT_1 || port == PORT_2);
    emu->put(Cmd::JOY_EVENT, GamePadCmd { .port = port, .action = action });
}

void
Tiara::joystickStateAsync(isize port, u8 state, u8 previous)
{
    assert(port == PORT_1 || port == PORT_2);
    emu->put(Command(Cmd::JOY_STATE, JoyStateCmd { .port = port, .state = u32(previous) << 8 | u32(state) }));
}

void
Tiara::paddleAsync(isize port, isize nr, double position)
{
    assert(port == PORT_1 || port == PORT_2);
    emu->put(Command(Cmd::PADDLE_POS, PaddleCmd { .port = port, .nr = nr, .value = position }));
}

void
Tiara::movePaddleAsync(isize port, isize nr, double delta)
{
    assert(port == PORT_1 || port == PORT_2);
    emu->put(Command(Cmd::PADDLE_MOVE, PaddleCmd { .port = port, .nr = nr, .value = delta }));
}

void
Tiara::paddleButtonAsync(isize port, isize nr, bool pressed)
{
    assert(port == PORT_1 || port == PORT_2);
    emu->put(Command(Cmd::PADDLE_BUTTON, PaddleCmd { .port = port, .nr = nr, .value = double(pressed) }));
}

void
Tiara::keypadAsync(isize port, KeypadKey key, bool pressed)
{
    assert(port == PORT_1 || port == PORT_2);
    emu->put(Command(Cmd::KEYPAD_KEY, KeypadCmd { .port = port, .key = key, .down = pressed }));
}

std::unique_ptr<Snapshot>
Tiara::takeSnapshot(Compressor compressor)
{
    std::unique_ptr<Snapshot> result;
    call([&](Atari &atari) { result = atari.takeSnapshot(compressor); });
    return result;
}

void
Tiara::loadSnapshot(const Snapshot &snapshot)
{
    call([&](Atari &atari) { atari.loadSnapshot(snapshot); });
}

void
Tiara::saveSnapshot(const fs::path &path, Compressor compressor)
{
    call([&](Atari &atari) { atari.saveSnapshot(path, compressor); });
}

void
Tiara::loadSnapshot(const fs::path &path)
{
    call([&](Atari &atari) { atari.loadSnapshot(path); });
}

std::optional<RVMInfo>
Tiara::getRVMInfo() const
{
    std::optional<RVMInfo> result;

    emu->call([&] {
        if (auto *rvm = emu->main.getRVM()) result = RVMInfo { rvm->root(), rvm->getManifest() };
    });
    return result;
}

void
Tiara::loadVm(const fs::path &path)
{
    call([&](Atari &atari) { atari.loadVm(path); });
}

void
Tiara::hibernate(bool workspace, bool snapshot)
{
    call([&](Atari &atari) { atari.hibernate(workspace, snapshot); });
}

void
Tiara::hibernateAsync(bool workspace, bool snapshot)
{
    emu->callAsync([this, workspace, snapshot] {

        try { emu->main.hibernate(workspace, snapshot); } catch (...) {
            emu->main.msgQueue.put(Msg::HIBERNATED, std::current_exception());
        }
    });
}

void
Tiara::saveVmAs(const fs::path &path)
{
    call([&](Atari &atari) { atari.saveVmAs(path); });
}

void
Tiara::saveVmAsAsync(const fs::path &path)
{
    emu->callAsync([this, path] {

        try { emu->main.saveVmAs(path); } catch (...) {
            emu->main.msgQueue.put(Msg::HIBERNATED, std::current_exception());
        }
    });
}

void
Tiara::saveSnapshotAsync(Compressor compressor)
{
    emu->callAsync([this, compressor] {

        try { emu->main.saveSnapshot(compressor); } catch (...) {
            emu->main.msgQueue.put(Msg::SNAPSHOT_SAVED, std::current_exception());
        }
    });
}

void
Tiara::loadSnapshotAsync(const utl::UUID &uuid)
{
    // A failure is reported by the core
    emu->callAsync([this, uuid] { emu->main.loadSnapshot(uuid); });
}

void
Tiara::removeSnapshot(const utl::UUID &uuid)
{
    call([&](Atari &atari) { atari.removeSnapshot(uuid); });
}

void
Tiara::setSnapshotLimit(isize limit)
{
    call([&](Atari &atari) { atari.setSnapshotLimit(limit); });
}

void
Tiara::sendRpc(const string &packet)
{
    emu->main.remoteManager.rpcServer.send(packet);
}

void
Tiara::withTexture(const std::function<void(const Texture &)> &func) const
{
    emu->lockTexture();
    try { func(emu->getTexture()); } catch (...) { emu->unlockTexture(); throw; }
    emu->unlockTexture();
}

void
Tiara::withXRayTexture(const std::function<void(const Texture &)> &func) const
{
    emu->lockTexture();
    try { func(emu->getXRayTexture()); } catch (...) { emu->unlockTexture(); throw; }
    emu->unlockTexture();
}

std::vector<RecordedSignals>
Tiara::getSignals(isize line) const
{
    std::vector<RecordedSignals> result;
    inspect([&](const Atari &atari) {

        auto *signals = atari.tia.xray.getSignals(line);
        result.assign(signals, signals + Texture::width);
    });
    return result;
}

std::optional<XRayChannel>
Tiara::getXRayChannel(TIARegister reg)
{
    return XRay::channelOf(reg);
}

std::vector<LogicAnalyzerSample>
Tiara::getLogicTrace() const
{
    return emu->main.logicAnalyzer.getTrace();
}

string
Tiara::symbolize(u16 addr, bool read)
{
    return MemoryDebugger::symbolize(addr, read);
}

TIATraits
Tiara::getVideoTraits() const
{
    return emu->main.tia.getTraits();
}

u32
Tiara::getColor(isize nr) const
{
    assert(nr >= 0 && nr < 128);
    return emu->main.monitor.getColor(nr);
}

isize
Tiara::copyMono(float *buffer, isize n)
{
    return emu->main.audioPort.copyMono(buffer, n);
}

isize
Tiara::copyStereo(float *left, float *right, isize n)
{
    return emu->main.audioPort.copyStereo(left, right, n);
}

isize
Tiara::copyInterleaved(float *buffer, isize n)
{
    return emu->main.audioPort.copyInterleaved(buffer, n);
}

AudioPortMetrics
Tiara::getAudioMetrics() const
{
    return emu->main.audioPort.cacheMetrics();
}

float
Tiara::drawWaveform(u32 *buffer, isize width, isize height, float highest, u32 color, isize channel) const
{
    return emu->main.audioPort.drawWaveform(buffer, width, height, highest, color, channel);
}

AtariInfo
Tiara::getAtariInfo() const
{
    AtariInfo result;
    inspect([&](const Atari &atari) { result = atari.cacheInfo(); });
    return result;
}

CPUInfo
Tiara::getCPUInfo() const
{
    CPUInfo result;
    inspect([&](const Atari &atari) { result = atari.cpu.cacheInfo(); });
    return result;
}

PIAInfo
Tiara::getPIAInfo() const
{
    PIAInfo result;
    inspect([&](const Atari &atari) { result = atari.pia.cacheInfo(); });
    return result;
}

TIAInfo
Tiara::getTIAInfo() const
{
    TIAInfo result;
    inspect([&](const Atari &atari) { result = atari.tia.cacheInfo(); });
    return result;
}

void
Tiara::forceRegister(TIARegister reg, u8 value)
{
    emu->call([&] {

        auto mask = emu->get(Opt::TIA_REG_LOCK);
        auto bit = 1LL << long(reg);

        emu->set(Opt::TIA_REG_LOCK, mask & ~bit);
        emu->main.tia.poke(reg, value);
        emu->set(Opt::TIA_REG_LOCK, mask | bit);
        emu->markAsDirty();
    });
}

MemInfo
Tiara::getMemInfo() const
{
    return emu->main.mem.cacheInfo();
}

isize
Tiara::getBank() const
{
    isize result;
    inspect([&](const Atari &atari) { result = atari.cartPort.getBank(); });
    return result;
}

std::vector<u8>
Tiara::readMemory(u16 addr, isize count) const
{
    std::vector<u8> result(count);
    inspect([&](const Atari &atari) { for (isize i = 0; i < count; i++) result[i] = atari.mem.spy(u16(addr + i)); });
    return result;
}

std::vector<u8>
Tiara::readMemory(MemType type, u16 addr, isize count) const
{
    std::vector<u8> result(count);
    inspect([&](const Atari &atari) { for (isize i = 0; i < count; i++) result[i] = atari.mem.spy(u16(addr + i), type); });
    return result;
}

void
Tiara::stepIntoAsync()
{
    emu->put(Cmd::STEP_INTO);
}

void
Tiara::stepOverAsync()
{
    emu->put(Cmd::STEP_OVER);
}

void
Tiara::stepCycleAsync()
{
    emu->put(Cmd::STEP_CYCLE);
}

void
Tiara::finishLineAsync()
{
    emu->put(Cmd::FINISH_LINE);
}

void
Tiara::finishFrameAsync()
{
    emu->put(Cmd::FINISH_FRAME);
}

void
Tiara::breakAsync()
{
    emu->put(Cmd::CPU_BRK);
}

std::vector<DasmLine>
Tiara::disassemble(u16 addr, isize count) const
{
    std::vector<DasmLine> result;
    result.reserve(count);

    inspect([&](const Atari &atari) {

        for (isize i = 0; i < count; i++) {

            int len = 0;

            DasmLine line;
            line.addr = addr;
            line.addrText = atari.cpu.disassemble("%p", addr);
            line.bytes = atari.cpu.disassemble("%b", addr);
            line.instr = atari.cpu.disassemble("%i", addr, &len);
            result.push_back(line);

            addr += u16(std::max(len, 1));
        }
    });

    return result;
}

bool
Tiara::isTracking() const
{
    return emu->isTracking();
}

void
Tiara::trackOnAsync(isize source)
{
    emu->put(Cmd::TRACK_ON, i64(source));
}

void
Tiara::trackOffAsync(isize source)
{
    emu->put(Cmd::TRACK_OFF, i64(source));
}

void
Tiara::setAutoInspectionMaskAsync(u64 mask)
{
    emu->put(Cmd::INSPECTION_TARGET, i64(mask));
}

std::vector<DasmLine>
Tiara::getTrace() const
{
    std::vector<DasmLine> result;

    inspect([&](const Atari &atari) {

        auto &debugger = atari.cpu.debugger;
        isize count = debugger.loggedInstructions();
        result.reserve(count);

        for (isize i = 0; i < count; i++) {

            DasmLine line;
            line.addr = debugger.loggedPC0Abs(i);
            line.addrText = debugger.disassembleRecorded("%p", i);
            line.bytes = debugger.disassembleRecorded("%b", i);
            line.flags = debugger.disassembleRecorded("%f", i);
            line.instr = debugger.disassembleRecorded("%i", i);
            result.push_back(line);
        }
    });

    return result;
}

void
Tiara::clearTrace()
{
    emu->suspend();
    emu->main.cpu.debugger.clearLog();
    emu->resume();
}

std::vector<GuardInfo>
Tiara::getGuards(GuardType type) const
{
    std::vector<GuardInfo> result;

    inspect([&](const Atari &atari) {

        auto &debugger = atari.cpu.debugger;
        auto &guards =
        type == GuardType::BREAKPOINT ? (const peddle::Guards &)debugger.breakpoints :
        type == GuardType::WATCHPOINT ? debugger.watchpoints :
        atari.tia.beamTraps.getGuards();

        for (isize i = 0; i < guards.elements(); i++) {

            auto *guard = guards.guardNr(i);
            result.push_back(GuardInfo { .addr = guard->addr, .enabled = guard->enabled, .ignore = guard->ignore });
        }
    });

    return result;
}

void
Tiara::setGuardAtAsync(GuardType type, u32 addr)
{
    emu->put(Command(Cmd::GUARD_SET_AT, GuardCmd { .list = type, .addr = addr }));
}

void
Tiara::moveGuardAsync(GuardType type, isize nr, u32 addr)
{
    emu->put(Command(Cmd::GUARD_MOVE_NR, GuardCmd { .list = type, .nr = nr, .addr = addr }));
}

void
Tiara::toggleGuardAsync(GuardType type, isize nr)
{
    emu->put(Command(Cmd::GUARD_TOGGLE_NR, GuardCmd { .list = type, .nr = nr }));
}

void
Tiara::removeGuardAsync(GuardType type, isize nr)
{
    emu->put(Command(Cmd::GUARD_REMOVE_NR, GuardCmd { .list = type, .nr = nr }));
}

void
Tiara::removeAllGuardsAsync(GuardType type)
{
    emu->put(Command(Cmd::GUARD_REMOVE_ALL, GuardCmd { .list = type }));
}

isize
Tiara::execScriptAsync(const fs::path &path)
{
    return emu->main.retroShell.asyncExecScript(path);
}

isize
Tiara::execScriptAsync(const string &contents)
{
    return emu->main.retroShell.asyncExecScript(contents);
}

void
Tiara::pressAsync(RSKey key, bool shift)
{
    emu->put(Command(Cmd::RSH_PRESS_KEY, i64(key), i64(shift)));
}

void
Tiara::pressAsync(char c)
{
    emu->put(Cmd::RSH_PRESS_CHAR, i64(c));
}

void
Tiara::pressAsync(const string &text)
{
    emu->put(Cmd::RSH_PRESS_TEXT, text);
}

isize
Tiara::shellCursor() const
{
    emu->suspend();
    isize result = emu->main.retroShell.cursorRel();
    emu->resume();

    return result;
}

string
Tiara::shellText() const
{
    emu->suspend();
    string result = emu->main.retroShell.text();
    emu->resume();

    return result;
}

void
Tiara::setShellStream(std::ostream &os)
{
    emu->call([&] { emu->main.retroShell.setStream(os); });
}

void
Tiara::call(const std::function<void(Atari &)> &func)
{
    emu->call([&] {

        // The function may change anything
        emu->markAsDirty();
        func(emu->main);
    });
}

void
Tiara::inspect(const std::function<void(const Atari &)> &func) const
{
    emu->suspend();
    try { func(emu->main); } catch (...) { emu->resume(); throw; }
    emu->resume();
}


//
// Component API (in the style of VirtualC64.h)
//

DefaultsAPI Tiara::defaults(&Emulator::defaults);

void
API::suspend()
{
    emu->suspend();
}

void 
API::resume()
{
    emu->resume();
}

bool 
API::isUserThread() const
{
    return !emu->isEmulatorThread();
}

const EmulatorInfo &
Tiara::getCachedInfo() const
{
    return emu->info.backed();
}

bool
Tiara::isPoweredOff() const
{
    return emu->isPoweredOff();
}

bool
Tiara::isSuspended() const
{
    return emu->isSuspended();
}

bool
Tiara::isHalted() const
{
    return emu->isHalted();
}

void 
Tiara::checkReady() const
{
    return emu->checkReady();
}

void
Tiara::warpOn(isize source)
{
    if (source < 0 || source > 6) throw CoreError(CoreError::OPT_INV_ARG, "0...6");
    emu->sendAndWait(Command(Cmd::WARP_ON, source));
}

void
Tiara::warpOff(isize source)
{
    if (source < 0 || source > 6) throw CoreError(CoreError::OPT_INV_ARG, "0...6");
    emu->sendAndWait(Command(Cmd::WARP_OFF, source));
}

void
Tiara::trackOn(isize source)
{
    if (source < 0 || source > 6) throw CoreError(CoreError::OPT_INV_ARG, "0...6");
    emu->sendAndWait(Command(Cmd::TRACK_ON, source));
}

void
Tiara::trackOff(isize source)
{
    if (source < 0 || source > 6) throw CoreError(CoreError::OPT_INV_ARG, "0...6");
    emu->sendAndWait(Command(Cmd::TRACK_OFF, source));
}

void
Tiara::stepCycle()
{
    emu->sendAndWait(Command(Cmd::STEP_CYCLE));
}

void
Tiara::stepInto()
{
    emu->sendAndWait(Command(Cmd::STEP_INTO));
}

void
Tiara::stepOver()
{
    emu->sendAndWait(Command(Cmd::STEP_OVER));
}

void
Tiara::finishLine()
{
    emu->sendAndWait(Command(Cmd::FINISH_LINE));
}

void
Tiara::finishFrame()
{
    emu->sendAndWait(Command(Cmd::FINISH_FRAME));
}

void
Tiara::exportConfig(const fs::path &path, bool diff) const
{
    emu->main.exportConfig(path, diff);
}

void
Tiara::exportConfig(std::ostream &stream, bool diff) const
{
    emu->main.exportConfig(stream, diff);
}

void
Tiara::callAsync(std::function<void()> fn, std::function<void(std::exception_ptr)> done)
{
    emu->callAsync(std::move(fn), std::move(done));
}

void
Tiara::put(const Command &cmd)
{
    emu->sendAndWait(cmd);
}

void
Tiara::putAsync(const Command &cmd)
{
    emu->put(cmd);
}

Emulator &
Tiara::getEmulator()
{
    return *emu;
}

Atari &
Tiara::getAtari()
{
    return emu->main;
}

Memory &
Tiara::getMemory()
{
    return emu->main.mem;
}

CPU &
Tiara::getCPU()
{
    return emu->main.cpu;
}

PIA &
Tiara::getPIA()
{
    return emu->main.pia;
}

TIA &
Tiara::getTIA()
{
    return emu->main.tia;
}

AudioPort &
Tiara::getAudioPort()
{
    return emu->main.audioPort;
}

VideoPort &
Tiara::getVideoPort()
{
    return emu->main.videoPort;
}

XRay &
Tiara::getXRay()
{
    return emu->main.tia.xray;
}

LogicAnalyzer &
Tiara::getLogicAnalyzer()
{
    return emu->main.logicAnalyzer;
}

ControlPort &
Tiara::getControlPort(isize nr)
{
    switch (nr) {

        case PORT_1: return emu->main.port1;
        case PORT_2: return emu->main.port2;

        default:
            throw CoreError(CoreError::OPT_INV_ARG, "0, 1");
    }
}

Joystick &
Tiara::getJoystick(isize port)
{
    return getControlPort(port).joystick;
}

Paddle &
Tiara::getPaddle(isize port)
{
    return getControlPort(port).paddle;
}

CartPort &
Tiara::getCartPort()
{
    return emu->main.cartPort;
}

RemoteManager &
Tiara::getRemoteManager()
{
    return emu->main.remoteManager;
}

RetroShell &
Tiara::getRetroShell()
{
    return emu->main.retroShell;
}

Defaults &
Tiara::getDefaults()
{
    return emu->defaults;
}

//
// C64
//

u64
AtariAPI::getAutoInspectionMask() const
{
    return atari->getAutoInspectionMask();
}

void
AtariAPI::setAutoInspectionMask(u64 mask)
{
    atari->setAutoInspectionMask(mask);
}

const AtariInfo &
AtariAPI::getInfo() const
{
    return atari->info.current();
}

const AtariInfo &
AtariAPI::getCachedInfo() const
{
    return atari->info.backed();
}

std::optional<RVMInfo>
AtariAPI::getRVMInfo() const
{
    std::optional<RVMInfo> result;
    emu->call([&]{
        if (auto *rvm = atari->getRVM()) result = RVMInfo { rvm->root(), rvm->getManifest() };
    });
    return result;
}

bool
AtariAPI::isWorkspaceOption(Opt opt) const
{
    // Which component owns an option never changes. No need to sync.
    return atari->isWorkspaceOption(opt);
}

void
AtariAPI::loadVm(const std::filesystem::path &path)
{
    emu->call([&]{ atari->loadVm(path); });
}

void
AtariAPI::saveVmAsAsync(const std::filesystem::path &path)
{
    emu->callAsync([this, path]{
        try { atari->saveVmAs(path); } catch (...) {
            atari->msgQueue.put(Msg::HIBERNATED, std::current_exception());
        }
    });
}

void
AtariAPI::saveSnapshotAsync(utl::Compressor compressor)
{
    emu->callAsync([this, compressor]{
        try { atari->saveSnapshot(compressor); } catch (...) {
            atari->msgQueue.put(Msg::SNAPSHOT_SAVED, std::current_exception());
        }
    });
}

void
AtariAPI::removeSnapshot(const utl::UUID &uuid)
{
    emu->call([&]{ atari->removeSnapshot(uuid); });
}

isize
AtariAPI::defaultSnapshotLimit()
{
    return Atari::defaultSnapshotLimit;
}

utl::UUID
AtariAPI::saveScreenshot(const u8 *data, isize size, const string &extension)
{
    utl::UUID result;
    emu->call([&]{ result = atari->saveScreenshot(data, size, extension); });
    return result;
}

void
AtariAPI::removeScreenshot(const utl::UUID &uuid)
{
    emu->call([&]{ atari->removeScreenshot(uuid); });
}

std::unique_ptr<Snapshot>
AtariAPI::takeSnapshot(utl::Compressor compressor)
{
    return atari->takeSnapshot(compressor);
}

void
AtariAPI::loadSnapshot(const Snapshot &snapshot)
{
    emu->call([&]{ atari->loadSnapshot(snapshot); });
}

void
AtariAPI::loadSnapshot(const std::filesystem::path &path)
{
    emu->call([&]{ atari->loadSnapshot(Snapshot(path)); });
}

void
AtariAPI::loadSnapshotAsync(const std::filesystem::path &path)
{
    emu->callAsync([this, path]{ atari->loadSnapshot(Snapshot(path)); });
}

void
AtariAPI::saveSnapshot(const std::filesystem::path &path, utl::Compressor compressor) const
{
    atari->takeSnapshot(compressor)->writeToFile(path);
}


//
// Components (Cartridge port)
//

const CartPortInfo &
CartPortAPI::getCartridgeTraits() const
{
    return cartPort->getTraits();
}

void
CartPortAPI::attachCartridge(const std::filesystem::path &path, bool reset)
{
    emu->call([&]{ cartPort->attachCartridge(path, reset); });
}

void
CartPortAPI::attachCartridgeAsync(const std::filesystem::path &path, bool reset)
{
    emu->callAsync([this, path, reset]{ cartPort->attachCartridge(path, reset); });
}

void
CartPortAPI::attachTestCartridge()
{
    emu->call([&]{ cartPort->attachTestCartridge(); });
}

void
CartPortAPI::detachCartridge()
{
    emu->call([&]{ cartPort->detachCartridge(); });
}

//
// Components (Guards)
//

void
GuardsAPI::send(Cmd cmd, isize nr, u32 addr, isize ignores, bool wait)
{
    auto command = Command(cmd, GuardCmd { .list = type, .nr = nr, .addr = addr, .ignores = ignores });
    wait ? emu->sendAndWait(command) : emu->put(command);
}

isize
GuardsAPI::elements() const
{
    return guards->elements();
}

std::optional<GuardInfo>
GuardsAPI::guardNr(isize nr) const
{
    if (auto *guard = guards->guardNr(nr)) {
        return GuardInfo { .addr = guard->addr, .enabled = guard->enabled, .ignore = guard->ignore };
    }
    return { };
}

std::optional<GuardInfo>
GuardsAPI::guardAt(u32 target) const
{
    if (auto *guard = guards->guardAt(target)) {
        return GuardInfo { .addr = guard->addr, .enabled = guard->enabled, .ignore = guard->ignore };
    }
    return { };
}

void GuardsAPI::setAt(u32 target, isize ignores) { send(Cmd::GUARD_SET_AT, 0, target, ignores, true); }
void GuardsAPI::setAtAsync(u32 target, isize ignores) { send(Cmd::GUARD_SET_AT, 0, target, ignores, false); }
void GuardsAPI::moveTo(isize nr, u32 target) { send(Cmd::GUARD_MOVE_NR, nr, target, 0, true); }
void GuardsAPI::moveToAsync(isize nr, u32 target) { send(Cmd::GUARD_MOVE_NR, nr, target, 0, false); }
void GuardsAPI::remove(isize nr) { send(Cmd::GUARD_REMOVE_NR, nr, 0, 0, true); }
void GuardsAPI::removeAsync(isize nr) { send(Cmd::GUARD_REMOVE_NR, nr, 0, 0, false); }
void GuardsAPI::removeAt(u32 target) { send(Cmd::GUARD_REMOVE_AT, 0, target, 0, true); }
void GuardsAPI::removeAtAsync(u32 target) { send(Cmd::GUARD_REMOVE_AT, 0, target, 0, false); }
void GuardsAPI::removeAll() { send(Cmd::GUARD_REMOVE_ALL, 0, 0, 0, true); }
void GuardsAPI::removeAllAsync() { send(Cmd::GUARD_REMOVE_ALL, 0, 0, 0, false); }
void GuardsAPI::enable(isize nr) { send(Cmd::GUARD_ENABLE_NR, nr, 0, 0, true); }
void GuardsAPI::enableAsync(isize nr) { send(Cmd::GUARD_ENABLE_NR, nr, 0, 0, false); }
void GuardsAPI::enableAt(u32 target) { send(Cmd::GUARD_ENABLE_AT, 0, target, 0, true); }
void GuardsAPI::enableAtAsync(u32 target) { send(Cmd::GUARD_ENABLE_AT, 0, target, 0, false); }
void GuardsAPI::enableAll() { send(Cmd::GUARD_ENABLE_ALL, 0, 0, 0, true); }
void GuardsAPI::enableAllAsync() { send(Cmd::GUARD_ENABLE_ALL, 0, 0, 0, false); }
void GuardsAPI::disable(isize nr) { send(Cmd::GUARD_DISABLE_NR, nr, 0, 0, true); }
void GuardsAPI::disableAsync(isize nr) { send(Cmd::GUARD_DISABLE_NR, nr, 0, 0, false); }
void GuardsAPI::disableAt(u32 target) { send(Cmd::GUARD_DISABLE_AT, 0, target, 0, true); }
void GuardsAPI::disableAtAsync(u32 target) { send(Cmd::GUARD_DISABLE_AT, 0, target, 0, false); }
void GuardsAPI::disableAll() { send(Cmd::GUARD_DISABLE_ALL, 0, 0, 0, true); }
void GuardsAPI::disableAllAsync() { send(Cmd::GUARD_DISABLE_ALL, 0, 0, 0, false); }
void GuardsAPI::toggle(isize nr) { send(Cmd::GUARD_TOGGLE_NR, nr, 0, 0, true); }
void GuardsAPI::toggleAsync(isize nr) { send(Cmd::GUARD_TOGGLE_NR, nr, 0, 0, false); }

//
// CPU
//

const CPUInfo &
CPUAPI::getInfo() const
{
    return cpu->info.current();
}

const CPUInfo &
CPUAPI::getCachedInfo() const
{
    return cpu->info.backed();
}



//
// CPU debugger
//

namespace {

void
checkDisassemblyFormat(const string &fmt)
{
    for (usize i = 0; i < fmt.size(); i++) {

        if (fmt[i] != '%') continue;

        while (++i < fmt.size() && isdigit(fmt[i])) { }

        if (i >= fmt.size()) throw CoreError(CoreError::OPT_INV_ARG, "A directive after %");
        if (!strchr("lpaxysbif", fmt[i])) throw CoreError(CoreError::OPT_INV_ARG, "l, p, a, x, y, s, b, i, or f after %");
    }
}

}

isize
CPUDebuggerAPI::loggedInstructions() const
{
    return cpu->debugger.loggedInstructions();
}

void
CPUDebuggerAPI::clearLog()
{
    cpu->debugger.clearLog();
}

RecordedInstruction
CPUDebuggerAPI::logEntry(isize nr) const
{
    return cpu->debugger.logEntryAbs(nr);
}

void
CPUDebuggerAPI::setNumberFormat(DasmNumberFormat instrFormat, DasmNumberFormat dataFormat)
{
    auto style = cpu->getDasmStyle();
    style.instr = instrFormat;
    style.data = dataFormat;
    cpu->setDasmStyle(style);
}

string
CPUDebuggerAPI::disassemble(u16 addr, const string &fmt, isize *len) const
{
    checkDisassemblyFormat(fmt);

    int length = 0;
    auto result = cpu->disassemble(fmt, addr, &length);
    if (len) *len = length;

    return result;
}

string
CPUDebuggerAPI::disassemble(u16 addr, const string &fmt, const DasmStyle &style, isize *len) const
{
    checkDisassemblyFormat(fmt);

    int length = 0;
    auto result = cpu->disassemble(fmt, addr, style, &length);
    if (len) *len = length;

    return result;
}

string
CPUDebuggerAPI::disassemble(u16 addr, const string &fmt, DasmNumbers numbers, isize *len) const
{
    return disassemble(addr, fmt, cpu->dasmStyle(numbers), len);
}

string
CPUDebuggerAPI::disassembleRecorded(isize nr, const string &fmt, isize *len) const
{
    checkDisassemblyFormat(fmt);

    int length = 0;
    auto result = cpu->debugger.disassembleRecorded(fmt, nr, &length);
    if (len) *len = length;

    return result;
}

string
CPUDebuggerAPI::disassembleRecorded(isize nr, const string &fmt, const DasmStyle &style, isize *len) const
{
    checkDisassemblyFormat(fmt);

    int length = 0;
    auto result = cpu->debugger.disassembleRecorded(fmt, nr, style, &length);
    if (len) *len = length;

    return result;
}

string
CPUDebuggerAPI::disassembleRecorded(isize nr, const string &fmt, DasmNumbers numbers, isize *len) const
{
    return disassembleRecorded(nr, fmt, cpu->dasmStyle(numbers), len);
}


//
// Memory debugger
//

namespace {

utl::Dumpable::DataProvider
provider(const Memory &mem, u16 addr, isize bytes, MemType src)
{
    return [&mem, addr, bytes, src](isize offset, isize n) -> std::optional<isize> {

        isize value = 0;

        while (n-- > 0) {

            if (offset >= bytes) return {};
            value = value << 8 | mem.spy(u16(addr + offset++), src);
        }
        return value;
    };
}

string
numberDump(const Memory &mem, MemType src, u16 addr, isize bytes, isize sz, isize base)
{
    isize group = (sz == 2 || sz == 4) ? sz : 1;
    string unit = group == 4 ? "%l " : group == 2 ? "%w " : "%b ";

    // Unmapped memory is shown as '--', no matter which number system is used
    if (src == MemType::NONE) unit = string(2 * group, '-') + " ";

    string fmt;
    for (isize i = 0; i < bytes / group; i++) fmt += unit;
    if (src == MemType::NONE) return fmt;

    std::stringstream ss;
    utl::Dumpable::dump(ss, { .base = base, .uppercase = true, .pad = '0' }, fmt, provider(mem, addr, bytes, src));
    return ss.str();
}

}

string
MemoryDebuggerAPI::ascDump(MemType src, u16 addr, isize bytes) const
{
    // Unmapped memory has no text representation
    if (src == MemType::NONE) return "";

    string fmt;
    for (isize i = 0; i < bytes; i++) fmt += "%c";

    // Only a part of the character set is shown as it is
    auto printable = [](int c) { return (c >= 32 && c <= 57) || (c >= 65 && c <= 90); };

    std::stringstream ss;
    utl::Dumpable::dump(ss, { .base = 16, .printable = printable }, fmt, provider(*mem, addr, bytes, src));
    return ss.str();
}

string
MemoryDebuggerAPI::hexDump(MemType src, u16 addr, isize bytes, isize sz) const
{
    return numberDump(*mem, src, addr, bytes, sz, 16);
}

string
MemoryDebuggerAPI::decDump(MemType src, u16 addr, isize bytes, isize sz) const
{
    return numberDump(*mem, src, addr, bytes, sz, 10);
}

string
MemoryDebuggerAPI::memDump(MemType src, u16 addr, isize bytes, isize sz) const
{
    return hexDump(src, addr, bytes, sz) + "  " + ascDump(src, addr, bytes);
}

//
// Memory
//

const MemConfig &
MemoryAPI::getConfig() const
{
    return mem->getConfig();
}

void
MemoryAPI::drawHeatmap(u32 *buffer, isize width, isize height) const
{
    mem->heatmap->draw(buffer, width, height);
}

const MemInfo &
MemoryAPI::getInfo() const
{
    return mem->info.current();
}

const MemInfo &
MemoryAPI::getCachedInfo() const
{
    return mem->info.backed();
}

u8
MemoryAPI::peek(u16 addr) const
{
    return mem->spy(addr);
}

void
MemoryAPI::poke(u16 addr, u8 val)
{
    mem->poke(addr, val);
}

//
// PIA
//

const PIAConfig &
PIAAPI::getConfig() const
{
    return pia->getConfig();
}

const PIAInfo &
PIAAPI::getInfo() const
{
    return pia->info.current();
}

const PIAInfo &
PIAAPI::getCachedInfo() const
{
    return pia->info.backed();
}

//
// TIA
//

const TIATraits &
TIAAPI::getTraits() const
{
    return tia->getTraits();
}

const TIAConfig &
TIAAPI::getConfig() const
{
    return tia->getConfig();
}

const TIAInfo &
TIAAPI::getInfo() const
{
    return tia->info.current();
}

const TIAInfo &
TIAAPI::getCachedInfo() const
{
    return tia->info.backed();
}

const TIAMetrics &
TIAAPI::getMetrics() const
{
    return tia->metrics.current();
}

const TIAMetrics &
TIAAPI::getCachedMetrics() const
{
    return tia->metrics.backed();
}

u32
TIAAPI::getColor(isize nr) const
{
    return tia->monitor.getColor(nr);
}

u32
TIAAPI::getColor(isize nr, Palette palette) const
{
    return 0; // tia->getColor(nr, palette);
}

/*
void
TIAAPI::setColor(TIARegister reg, u8 r, u8 g, u8 b)
{
    tia->setColor(reg, r, g, b);
}
*/

void
TIAAPI::lockReg(TIARegister reg)
{
    emu->set(Opt::TIA_REG_LOCK, emu->get(Opt::TIA_REG_LOCK) | (1LL << long(reg)));
}

void
TIAAPI::unlockReg(TIARegister reg)
{
    emu->set(Opt::TIA_REG_LOCK, emu->get(Opt::TIA_REG_LOCK) & ~(1LL << long(reg)));
}

void
TIAAPI::toggleRegLock(TIARegister reg)
{
    emu->set(Opt::TIA_REG_LOCK, emu->get(Opt::TIA_REG_LOCK) ^ (1LL << long(reg)));
}

void
TIAAPI::watchReg(TIARegister reg)
{
    emu->set(Opt::TIA_REG_WATCH, emu->get(Opt::TIA_REG_WATCH) | (1LL << long(reg)));
}

void
TIAAPI::unwatchReg(TIARegister reg)
{
    emu->set(Opt::TIA_REG_WATCH, emu->get(Opt::TIA_REG_WATCH) & ~(1LL << long(reg)));
}

void
TIAAPI::toggleRegWatch(TIARegister reg)
{
    emu->set(Opt::TIA_REG_WATCH, emu->get(Opt::TIA_REG_WATCH) ^ (1LL << long(reg)));
}

//
// Audio port
//

const AudioPortConfig &
AudioPortAPI::getConfig() const
{
    return audioPort->getConfig();
}

const AudioPortInfo &
AudioPortAPI::getInfo() const
{
    return audioPort->info.current();
}

const AudioPortInfo &
AudioPortAPI::getCachedInfo() const
{
    return audioPort->info.backed();
}

float
AudioPortAPI::drawL(u32 *buffer, isize width, isize height, float maxAmp, u32 color) const
{
    return audioPort->stream.drawL(buffer, width, height, maxAmp, color);
}

float
AudioPortAPI::drawR(u32 *buffer, isize width, isize height, float maxAmp, u32 color) const
{
    return audioPort->stream.drawR(buffer, width, height, maxAmp, color);
}

const AudioPortMetrics &
AudioPortAPI::getMetrics() const
{
    return audioPort->metrics.current();
}

const AudioPortMetrics &
AudioPortAPI::getCachedMetrics() const
{
    return audioPort->metrics.backed();
}

isize
AudioPortAPI::copyMono(float *buffer, isize n)
{
    return audioPort->copyMono(buffer, n);
}

isize
AudioPortAPI::copyStereo(float *left, float *right, isize n)
{
    return audioPort->copyStereo(left, right, n);
}

isize
AudioPortAPI::copyInterleaved(float *buffer, isize n)
{
    return audioPort->copyInterleaved(buffer, n);
}

float
AudioPortAPI::draw(u32 *buffer, isize width, isize height,
           float maxAmp, u32 color, isize source) const
{
    return audioPort->drawWaveform(buffer, width, height, maxAmp, color, source);
}

//
// Video port
//

const VideoPortConfig &
VideoPortAPI::getConfig() const
{
    return videoPort->getConfig();
}

const u32 *
VideoPortAPI::getTexture() const
{
    return emu->getTexture().pixels.ptr;
}

const u32 *
VideoPortAPI::getXrayTexture() const
{
    return emu->getXRayTexture().pixels.ptr;
}


//
// Shader settings
//

std::map<string, string>
ShaderSettingsAPI::get() const
{
    return shaderSettings->get();
}

void
ShaderSettingsAPI::set(const string &name, const string &value)
{
    shaderSettings->set(name, value);
}

void
ShaderSettingsAPI::set(const std::map<string, string> &values)
{
    shaderSettings->set(values);
}

void
ShaderSettingsAPI::reset(const string &name)
{
    shaderSettings->reset(name);
}

void
ShaderSettingsAPI::reset()
{
    shaderSettings->reset();
}


//
// X-Ray
//

const XRayConfig &
XRayAPI::getConfig() const
{
    return xray->getConfig();
}


//
// Logic Analyzer
//

const LogicAnalyzerConfig &
LogicAnalyzerAPI::getConfig() const
{
    return logicAnalyzer->getConfig();
}

std::vector<LogicAnalyzerSample>
LogicAnalyzerAPI::getTrace() const
{
    return logicAnalyzer->getTrace();
}

//
// Joystick
//

const JoystickInfo &
JoystickAPI::getInfo() const
{
    return joystick->info.current();
}

const JoystickInfo &
JoystickAPI::getCachedInfo() const
{
    return joystick->info.backed();
}

const JoystickConfig &
JoystickAPI::getConfig() const
{
    return joystick->getConfig();
}

void
JoystickAPI::trigger(GamePadAction event)
{
    emu->put(Command(Cmd::JOY_EVENT, GamePadCmd { .port = joystick->objid, .action = event }));
}


//
// Paddle
//

const PaddleInfo &
PaddleAPI::getInfo() const
{
    return paddle->info.current();
}

const PaddleInfo &
PaddleAPI::getCachedInfo() const
{
    return paddle->info.backed();
}

//
// RemoteManager
//

const RemoteManagerInfo &
RemoteManagerAPI::getInfo() const
{
    return remoteManager->info.current();
}

const RemoteManagerInfo &
RemoteManagerAPI::getCachedInfo() const
{
    return remoteManager->info.backed();
}


//
// RetroShell
//

string
RetroShellAPI::text() const
{
    emu->suspend();
    string result = retroShell->text();
    emu->resume();

    return result;
}

isize
RetroShellAPI::cursorRel()
{
    emu->suspend();
    isize result = retroShell->cursorRel();
    emu->resume();

    return result;
}

void
RetroShellAPI::press(RSKey key, bool shift)
{
    emu->put(Command(Cmd::RSH_PRESS_KEY, i64(key), i64(shift)));
}

void
RetroShellAPI::press(char c)
{
    emu->put(Cmd::RSH_PRESS_CHAR, i64(c));
}

void
RetroShellAPI::press(const string &s)
{
    emu->put(Cmd::RSH_PRESS_TEXT, s);
}

void
RetroShellAPI::execScript(std::stringstream &ss)
{
    retroShell->asyncExecScript(ss);
}

void
RetroShellAPI::execScript(const std::ifstream &fs)
{
    retroShell->asyncExecScript(fs);
}

void
RetroShellAPI::execScript(const string &contents)
{
    retroShell->asyncExecScript(contents);
}

void
RetroShellAPI::setStream(std::ostream &os)
{
    emu->call([&] { retroShell->setStream(os); });
}




//
// Defaults
//

void
DefaultsAPI::load(const fs::path &path)
{
    defaults->load(path);
}

void
DefaultsAPI::load(std::ifstream &stream)
{
    defaults->load(stream);
}

void
DefaultsAPI::load(std::stringstream &stream)
{
    defaults->load(stream);
}

void
DefaultsAPI::save(const fs::path &path)
{
    defaults->save(path);
}

void
DefaultsAPI::save(std::ofstream &stream)
{
    defaults->save(stream);
}

void
DefaultsAPI::save(std::stringstream &stream)
{
    defaults->save(stream);
}

string
DefaultsAPI::getRaw(const string &key) const
{
    return defaults->getRaw(key);
}

i64
DefaultsAPI::get(const string &key) const
{
    return defaults->get(key);
}

i64
DefaultsAPI::get(Opt option, isize nr) const
{
    return defaults->get(option, nr);
}

string
DefaultsAPI::getFallbackRaw(const string &key) const
{
    return defaults->getFallbackRaw(key);
}

i64
DefaultsAPI::getFallback(const string &key) const
{
    return defaults->getFallback(key);
}

i64
DefaultsAPI::getFallback(Opt option, isize nr) const
{
    return defaults->getFallback(option, nr);
}

void
DefaultsAPI::set(const string &key, const string &value)
{
    defaults->set(key, value);
}

void
DefaultsAPI::set(Opt opt, const string &value)
{
    defaults->set(opt, value);
}

void
DefaultsAPI::set(Opt opt, const string &value, std::vector<isize> objids)
{
    defaults->set(opt, value, objids);
}

void
DefaultsAPI::set(Opt opt, i64 value)
{
    defaults->set(opt, value);
}

void
DefaultsAPI::set(Opt opt, i64 value, std::vector<isize> objids)
{
    defaults->set(opt, value, objids);
}

void
DefaultsAPI::setFallback(const string &key, const string &value)
{
    defaults->setFallback(key, value);
}

void
DefaultsAPI::setFallback(Opt opt, const string &value)
{
    defaults->setFallback(opt, value);
}

void
DefaultsAPI::setFallback(Opt opt, const string &value, std::vector<isize> objids)
{
    defaults->setFallback(opt, value, objids);
}

void
DefaultsAPI::setFallback(Opt opt, i64 value)
{
    defaults->setFallback(opt, value);
}

void
DefaultsAPI::setFallback(Opt opt, i64 value, std::vector<isize> objids)
{
    defaults->setFallback(opt, value, objids);
}

void
DefaultsAPI::remove()
{
    defaults->remove();
}

void
DefaultsAPI::remove(const string &key)
{
    defaults->remove(key);
}

void
DefaultsAPI::remove(Opt option)
{
    defaults->remove(option);
}

void
DefaultsAPI::remove(Opt option, std::vector <isize> objids)
{
    defaults->remove(option, objids);
}

}
