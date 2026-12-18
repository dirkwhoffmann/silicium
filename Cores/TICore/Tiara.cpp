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

Tiara::Tiara() : emu(std::make_unique<Emulator>())
{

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

}
