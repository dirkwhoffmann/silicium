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

void
Tiara::attachCartridge(const fs::path &path)
{
    call([&](Atari &atari) { atari.cartPort.attachCartridge(path); });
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
Tiara::withTexture(const std::function<void(const Texture &)> &func) const
{
    emu->lockTexture();
    try { func(emu->getTexture()); } catch (...) { emu->unlockTexture(); throw; }
    emu->unlockTexture();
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

}
