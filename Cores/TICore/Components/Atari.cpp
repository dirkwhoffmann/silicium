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
#include "Atari.h"
#include "Emulator.h"
#include "Option.h"
#include "RVMFile.h"
#include "Images/ImageError.h"
#include "utl/chrono.h"
#include "utl/gfx/Images.h"
#include <fstream>
#include <iomanip>
#include <map>

namespace tiara {

string
Atari::version()
{
    string result;

    result = std::to_string(VER_MAJOR) + "." + std::to_string(VER_MINOR);
    if constexpr (VER_SUBMINOR > 0) result += "." + std::to_string(VER_SUBMINOR);
    if constexpr (VER_BETA > 0) result += 'b' + std::to_string(VER_BETA);

    return result;
}

string
Atari::snapshotVersion()
{
    string result;

    result = std::to_string(SNP_MAJOR) + "." + std::to_string(SNP_MINOR);
    if constexpr (SNP_SUBMINOR > 0) result += "." + std::to_string(SNP_SUBMINOR);
    if constexpr (SNP_BETA > 0) result += 'b' + std::to_string(SNP_BETA);

    return result;
}

string
Atari::build()
{
    string db = debugBuild ? " [DEBUG BUILD]" : "";

    return version() + db + " (" + __DATE__ + " " + __TIME__ + ")";
}

string
Atari::prefix(long level, const std::source_location &loc) const
{
    constexpr isize verbosity = 4;

    std::string result;
    result.reserve(256);

    if (level == LOG_DEBUG && verbosity) {

        // Run-ahead prefix
        if (isRunAheadInstance()) {
            result += "[Run-ahead] ";
        }

        // verbosity >= 3: frame & position
        if constexpr (verbosity >= 3) {
            char buffer[64];
            std::snprintf(buffer, sizeof(buffer),
                          "[%llu] (%3d,%3d) ",
                          frame, int(tia.getY()), int(tia.getX()));
            result += buffer;
        }

        // verbosity >= 4: CPU PC
        if constexpr (verbosity >= 4) {
            char buffer[32];
            std::snprintf(buffer, sizeof(buffer),
                          "%04X ",
                          cpu.getPC0());
            result += buffer;
        }

        return result;

    } else {

        return CoreObject::prefix(level, loc);
    }
}

void
Atari::_didReset(bool hard)
{
    if (hard) flags = 0;

    // The CPU clock and the beam position may have changed
    scheduleInspection();
    tia.beamTraps.update();

    // Inform the GUI
    msgQueue.put(Msg::RESET);
}

void
Atari::_didLoad()
{
    nextTrigger = *std::min_element(std::begin(trigger), std::end(trigger));

    // These events belong to the host, not to the loaded state
    scheduleInspection();
    tia.beamTraps.update();
}

double
Atari::nativeRefreshRate() const
{
    return double(tia.getTraits().fps);
}

i64
Atari::nativeClockFrequency() const
{
    return tia.getTraits().cpuFrequency;
}

double
Atari::refreshRate() const
{
    if (config.vsync) {

        return double(host.getOption(Opt::HOST_REFRESH_RATE));

    } else {

        auto boost = config.speedBoost ? config.speedBoost : 100;
        return nativeRefreshRate() * boost / 100.0;
    }
}

void
Atari::resetConfigItems(const Defaults &defaults, isize objid)
{
    ConfigurableComponent::resetConfigItems(defaults, objid);
    shaderSettings.reset();
}

void
Atari::exportConfig(std::ostream &ss, bool diff, std::vector<Class> exclude) const
{
    ConfigurableComponent::exportConfig(ss, diff, exclude);
    shaderSettings.exportConfig(ss);
}

i64
Atari::get(Opt opt, isize objid) const
{
    logmsg(LOG_CNF, "get(%s, %ld)\n", OptEnum::key(opt), objid);

    auto target = routeOption(opt, objid);
    if (target == nullptr) throw CoreError(CoreError::OPT_INV_ID);
    return target->getOption(opt);
}

void
Atari::check(Opt opt, i64 value, const std::vector<isize> objids)
{
    value = overrideOption(opt, value);

    if (objids.empty()) {

        for (isize objid = 0;; objid++) {

            auto target = routeOption(opt, objid);
            if (target == nullptr) break;

            logmsg(LOG_CNF, "check(%s, %lld, %ld)\n", OptEnum::key(opt), value, objid);
            target->checkOption(opt, value);
        }
    }
    for (auto &objid : objids) {

        logmsg(LOG_CNF, "check(%s, %lld, %ld)\n", OptEnum::key(opt), value, objid);

        auto target = routeOption(opt, objid);
        if (target == nullptr) throw CoreError(CoreError::OPT_INV_ID);

        target->checkOption(opt, value);
    }
}

void
Atari::set(Opt opt, i64 value, const std::vector<isize> objids)
{
    if (!isInitialized()) initialize();

    /* Validate first: either all targets accept the value or none of them is
     * changed. A rejected value is reported by throwing; for a queued command,
     * the exception is caught in update() and sent to the GUI (Msg::CONFIG with the exception attached).
     */
    check(opt, value, objids);

    value = overrideOption(opt, value);

    if (objids.empty()) {

        for (isize objid = 0;; objid++) {

            auto target = routeOption(opt, objid);
            if (target == nullptr) break;

            logmsg(LOG_CNF, "set(%s, %lld, %ld)\n", OptEnum::key(opt), value, objid);
            target->setOption(opt, value);
        }
    }
    for (auto &objid : objids) {

        logmsg(LOG_CNF, "set(%s, %lld, %ld)\n", OptEnum::key(opt), value, objid);

        auto target = routeOption(opt, objid);
        if (target == nullptr) throw CoreError(CoreError::OPT_INV_ID);

        target->setOption(opt, value);
    }
}

void
Atari::set(Opt opt, const string &value, const std::vector<isize> objids)
{
    set(opt, OptionParser::parse(opt, value), objids);
}

void
Atari::set(const string &opt, const string &value, const std::vector<isize> objids)
{
    set(Opt(utl::parseEnum<OptEnum>(opt)), value, objids);
}

OptionList
Atari::presetOptions(MonitorPreset monitor)
{
    MonitorPresetEnum::validate(monitor);

    /* A monitor preset changes the color and the shader options. It leaves the
     * geometry (centering, zoom) untouched, because it reflects the user's
     * personal preference rather than the monitor type.
     */
    auto crt = monitor == MonitorPreset::CRT;

    return {

        { Opt::MON_PALETTE,             (i64)Palette::COLOR },
        { Opt::MON_BRIGHTNESS,          50 },
        { Opt::MON_CONTRAST,            100 },
        { Opt::MON_SATURATION,          50 },
        { Opt::MON_UPSCALER,            (i64)Upscaler::NONE },
        { Opt::MON_BLUR,                true },
        { Opt::MON_BLUR_RADIUS,         0 },
        { Opt::MON_BLOOM,               false },
        { Opt::MON_BLOOM_RADIUS,        200 },
        { Opt::MON_BLOOM_BRIGHTNESS,    200 },
        { Opt::MON_BLOOM_WEIGHT,        100 },
        { Opt::MON_DOTMASK,             (i64)(crt ? Dotmask::BISECTED : Dotmask::NONE) },
        { Opt::MON_DOTMASK_BRIGHTNESS,  550 },
        { Opt::MON_SCANLINES,           (i64)(crt ? Scanlines::SUPERIMPOSE : Scanlines::NONE) },
        { Opt::MON_SCANLINE_BRIGHTNESS, 550 },
        { Opt::MON_SCANLINE_WEIGHT,     110 },
        { Opt::MON_DISALIGNMENT,        0 },
        { Opt::MON_DISALIGNMENT_H,      250 },
        { Opt::MON_DISALIGNMENT_V,      250 }
    };
}

OptionList
Atari::presetOptions(ProfilePreset profile)
{
    ProfilePresetEnum::validate(profile);

    /* A profile preset changes how the emulator behaves. It sets all options
     * of the Performance panel and the autofire settings. It leaves the
     * hardware untouched.
     */
    auto gaming = profile == ProfilePreset::GAMING;

    return {

        // Performance
        { Opt::ATARI_WARP_MODE,         (i64)Warp::NEVER },
        { Opt::ATARI_VSYNC,             false },
        { Opt::ATARI_SPEED_BOOST,       100 },
        { Opt::ATARI_RUN_AHEAD,         gaming ? 3 : 0 },

        // Joystick
        { Opt::AUTOFIRE,                false },
        { Opt::AUTOFIRE_BURSTS,         false },
        { Opt::AUTOFIRE_BULLETS,        3 },
        { Opt::AUTOFIRE_DELAY,          5 }
    };
}

void
Atari::set(const OptionList &options)
{
    for (auto &o : options) {

        if (o.id < 0) {
            set(o.option, o.value);
        } else {
            set(o.option, o.value, { o.id });
        }
    }
}

void
Atari::set(MonitorPreset monitor)
{
    set(presetOptions(monitor));
}

void
Atari::set(ProfilePreset profile)
{
    set(presetOptions(profile));
}

Configurable *
Atari::routeOption(Opt opt, isize objid)
{
    return ConfigurableComponent::routeOption(opt, objid);
}

const Configurable *
Atari::routeOption(Opt opt, isize objid) const
{
    auto result = const_cast<Atari *>(this)->routeOption(opt, objid);
    return const_cast<const Configurable *>(result);
}

i64
Atari::overrideOption(Opt opt, i64 value) const
{
    static std::map<Opt,i64> overrides = OVERRIDES;

    if (overrides.find(opt) != overrides.end()) {

        logmsg(LOG_INFO, "Overriding option: %s = %lld\n", OptEnum::key(opt), value);
        return overrides[opt];
    }

    return value;
}

void
Atari::update(CmdQueue &queue)
{
    Command cmd;
    CmdQueue::Completion completion;

    while (queue.poll(cmd, completion)) {

        std::exception_ptr error;

        // Every command may change the state, so the run-ahead instance is outdated
        emulator.markAsDirty();

        logmsg(LOG_CMD, "Command: %s\n", CmdEnum::key(cmd.type));

        try {

            switch (cmd.type) {

                case Cmd::CONFIG:

                    set(cmd.config.option, cmd.config.value, {cmd.config.id});
                    break;

                case Cmd::CONFIG_ALL:

                    set(cmd.config.option, cmd.config.value, {});
                    break;

                case Cmd::CONFIG_MONITOR:

                    set(MonitorPreset(cmd.value));
                    break;

                case Cmd::CONFIG_PROFILE:

                    set(ProfilePreset(cmd.value));
                    break;

                case Cmd::NONE:

                    // Does nothing (used as a barrier, see Tiara::sync())
                    break;

                case Cmd::HARD_RESET:
                case Cmd::SOFT_RESET:
                case Cmd::POWER_ON:
                case Cmd::POWER_OFF:
                case Cmd::RUN:
                case Cmd::PAUSE:
                case Cmd::WARP_ON:
                case Cmd::WARP_OFF:
                case Cmd::TRACK_ON:
                case Cmd::TRACK_OFF:
                case Cmd::STEP_INTO:
                case Cmd::STEP_OVER:
                case Cmd::STEP_CYCLE:
                case Cmd::FINISH_LINE:
                case Cmd::FINISH_FRAME:
                case Cmd::HALT:
                case Cmd::INSPECTION_TARGET:
                case Cmd::PANEL_SWITCH:

                    processCommand(cmd);
                    break;

                case Cmd::CPU_BRK:

                    cpu.processCommand(cmd);
                    break;

                case Cmd::GUARD_SET_AT:
                case Cmd::GUARD_MOVE_NR:
                case Cmd::GUARD_REMOVE_NR:
                case Cmd::GUARD_REMOVE_AT:
                case Cmd::GUARD_REMOVE_ALL:
                case Cmd::GUARD_ENABLE_NR:
                case Cmd::GUARD_ENABLE_AT:
                case Cmd::GUARD_ENABLE_ALL:
                case Cmd::GUARD_DISABLE_NR:
                case Cmd::GUARD_DISABLE_AT:
                case Cmd::GUARD_DISABLE_ALL:
                case Cmd::GUARD_TOGGLE_NR:

                    if (cmd.guard.list == GuardType::BEAMTRAP) {
                        tia.beamTraps.processCommand(cmd);
                    } else {
                        cpu.processCommand(cmd);
                    }
                    break;

                case Cmd::CRT_ATTACH:

                    cartPort.attachCartridge(fs::path(cmd.str), bool(cmd.value));
                    break;

                case Cmd::CRT_DETACH:

                    cartPort.detachCartridge();
                    break;

                case Cmd::JOY_EVENT:

                    controlPort(cmd.action.port).processCommand(cmd);
                    break;

                case Cmd::JOY_STATE:

                    controlPort(cmd.joyState.port).processCommand(cmd);
                    break;

                case Cmd::PADDLE_POS:
                case Cmd::PADDLE_MOVE:
                case Cmd::PADDLE_BUTTON:

                    controlPort(cmd.paddle.port).processCommand(cmd);
                    break;

                case Cmd::KEYPAD_KEY:

                    controlPort(cmd.keypad.port).processCommand(cmd);
                    break;

                case Cmd::RSH_PRESS_KEY:

                    retroShell.press(RSKey(cmd.value), cmd.value2);
                    break;

                case Cmd::RSH_PRESS_CHAR:

                    retroShell.press(char(cmd.value));
                    break;

                case Cmd::RSH_PRESS_TEXT:

                    retroShell.press(cmd.str);
                    break;

                case Cmd::CALL:

                    // The sender waits for the function (see Emulator::call)
                    (*reinterpret_cast<const std::function<void()> *>(cmd.value2))();
                    break;

                case Cmd::RSH_EXECUTE:

                    retroShell.exec();
                    rshShell.exec();
                    rpcShell.exec();
                    break;

                case Cmd::FOCUS:

                    cmd.value ? focus() : unfocus();
                    break;

                default:
                    logmsg(LOG_FATAL, "Unhandled command: %s\n", CmdEnum::key(cmd.type));
                    fatalError;
            }

        } catch (std::exception &e) {

            logmsg(LOG_WARN, "Command: %s Exception: %s\n", CmdEnum::key(cmd.type), e.what());
            error = std::current_exception();

        }

        // Tell the GUI about a configuration request (a sender that waits for
        // the outcome gets the exception from its completion handler instead)
        auto isPreset = cmd.type == Cmd::CONFIG_MONITOR ||
                        cmd.type == Cmd::CONFIG_PROFILE;

        if (cmd.type == Cmd::CONFIG || cmd.type == Cmd::CONFIG_ALL || isPreset) {

            ConfigMsg cfg = isPreset ?
                ConfigMsg { .option = -1, .id = -1, .value = cmd.value } :
                ConfigMsg { .option = i32(cmd.config.option),
                            .id = cmd.type == Cmd::CONFIG ? i32(cmd.config.id) : -1,
                            .value = cmd.config.value };

            msgQueue.put(Msg::CONFIG, cfg, "", completion ? nullptr : error);
        }

        // Tell the sender that the command has been carried out
        if (completion) { try { completion(error); } catch (...) { } completion = nullptr; }
    }

    // Inform the GUI about new RetroShell content
    if (retroShell.isDirty) { retroShell.isDirty = false; msgQueue.put(Msg::RSH_UPDATE, 0); }
    if (rshShell.isDirty)   { rshShell.isDirty = false;   msgQueue.put(Msg::RSH_UPDATE, 1); }
    if (rpcShell.isDirty)   { rpcShell.isDirty = false;   msgQueue.put(Msg::RSH_UPDATE, 2); }

    // Start or stop the remote servers
    remoteManager.update();
}

void
Atari::computeFrame()
{
    cpu.watchpointPC = -1;
    cpu.breakpointPC = -1;

    /* The length of a frame is under the control of the game. A frame ends when
     * the TIA starts a vertical sync (see endFrame()), or if the beam reaches
     * the end of the texture.
     */
    for (auto current = frame; frame == current; ) {

        executeCycle();
        if (flags) processFlags();
    }
}

void
Atari::executeCycle()
{
    auto cycle = ++cpu.clock;

    // The timer counts before the CPU gets access to it
    if (nextTrigger <= cycle) processEvents(cycle);
    cpu.phi2<CPUModel::MOS_6507>();

    // A CPU cycle equals three color clock cycles
    tia.execute();
}

const char *
Atari::eventName(EventSlot slot, EventID id)
{
    if (id == EVENT_NONE) return "none";

    switch (slot) {

        case SLOT_PIA:

            switch (id) {

                case PIA_TICK:      return "PIA_TICK";
                case PIA_EXPIRE:    return "PIA_EXPIRE";
                default:            break;
            }
            break;

        case SLOT_SEC:

            switch (id) {

                case SEC_TRIGGER:   return "SEC_TRIGGER";
                default:            break;
            }
            break;

        case SLOT_TER:

            switch (id) {

                case TER_TRIGGER:   return "TER_TRIGGER";
                default:            break;
            }
            break;

        case SLOT_BTR:

            switch (id) {

                case BTR_TRIGGER:   return "BTR_TRIGGER";
                default:            break;
            }
            break;

        case SLOT_INS:

            switch (id) {

                case INS_INSPECT:   return "INS_INSPECT";
                default:            break;
            }
            break;

        default:
            break;
    }
    return "*** INVALID ***";
}

void
Atari::processEvents(Cycle cycle)
{
    //
    // Check primary slots
    //

    if (isDue<SLOT_PIA>(cycle)) pia.processEvent();

    if (isDue<SLOT_SEC>(cycle)) {

        //
        // Check secondary slots
        //

        if (isDue<SLOT_TER>(cycle)) {

            //
            // Check tertiary slots
            //

            if (isDue<SLOT_BTR>(cycle)) tia.beamTraps.processEvent();
            if (isDue<SLOT_INS>(cycle)) { inspect(); scheduleInspection(); }

            // Determine the next trigger cycle for all tertiary slots
            updateTertiaryTrigger();
        }

        // Determine the next trigger cycle for all secondary slots
        updateSecondaryTrigger();
    }

    // Determine the next trigger cycle for all primary slots
    nextTrigger = *std::min_element(trigger, trigger + SLOT_SEC + 1);
}

void
Atari::processFlags()
{
    bool interrupt = false;

    if (flags & RL::BREAKPOINT) {

        clearFlag(RL::BREAKPOINT);
        msgQueue.put(Msg::BREAKPOINT_REACHED, CpuMsg {u16(cpu.breakpointPC)});
        interrupt = true;
    }

    if (flags & RL::WATCHPOINT) {

        clearFlag(RL::WATCHPOINT);
        msgQueue.put(Msg::WATCHPOINT_REACHED, CpuMsg {u16(cpu.watchpointPC)});
        interrupt = true;
    }

    if (flags & RL::BEAMTRAP) {

        clearFlag(RL::BEAMTRAP);
        msgQueue.put(Msg::BEAMTRAP_REACHED);
        interrupt = true;
    }

    if (flags & RL::STOP) {

        clearFlag(RL::STOP);
        interrupt = true;
    }

    if (flags & RL::CPU_JAM) {

        clearFlag(RL::CPU_JAM);
        msgQueue.put(Msg::CPU_JAMMED);
        interrupt = true;
    }

    if (flags & RL::SINGLE_STEP) {

        if ((!stepTo.has_value() && cpu.inFetchPhase()) || stepTo == cpu.getPC0()) {

            clearFlag(RL::SINGLE_STEP);
            msgQueue.put(Msg::STEP);
            interrupt = true;
        }
    }

    if (flags & RL::SINGLE_CYCLE) {

        clearFlag(RL::SINGLE_CYCLE);
        msgQueue.put(Msg::STEP);
        interrupt = true;
    }

    if (flags & RL::FINISH_LINE) {

        // The TIA starts a new line within the first three color clock cycles
        if (tia.getX() <= 3) {

            clearFlag(RL::FINISH_LINE);
            msgQueue.put(Msg::EOL_REACHED);
            interrupt = true;
        }
    }

    if (flags & RL::FINISH_FRAME) {

        if (frame != stepFrame) {

            clearFlag(RL::FINISH_FRAME);
            msgQueue.put(Msg::EOF_REACHED);
            interrupt = true;
        }
    }

    if (interrupt) throw StateChangeException((long)ExecState::PAUSED);
}

void
Atari::fastForward(isize frames)
{
    auto target = frame + frames;

    // Execute until the target frame has been reached
    while (frame < target) computeFrame();
}

void
Atari::_powerOn()
{
    logmsg(LOG_RUN, "_powerOn\n");

    hardReset();
    msgQueue.put(Msg::POWER, 1);
    remoteManager.rpcServer.reportState();
}

void
Atari::_powerOff()
{
    logmsg(LOG_RUN, "_powerOff\n");

    msgQueue.put(Msg::POWER, 0);
    remoteManager.rpcServer.reportState();
}

void
Atari::_run()
{
    logmsg(LOG_RUN, "_run\n");

    msgQueue.put(Msg::RUN);
    remoteManager.rpcServer.reportState();
}

void
Atari::_pause()
{
    logmsg(LOG_RUN, "_pause\n");

    // Clear pending runloop flags
    flags = 0;

    msgQueue.put(Msg::PAUSE);
    remoteManager.rpcServer.reportState();
}

void
Atari::_halt()
{
    logmsg(LOG_RUN, "_halt\n");

    msgQueue.put(Msg::SHUTDOWN);
}

void
Atari::_warpOn()
{
    logmsg(LOG_RUN, "_warpOn\n");

    msgQueue.put(Msg::WARP, 1);
}

void
Atari::_warpOff()
{
    logmsg(LOG_RUN, "_warpOff\n");

    msgQueue.put(Msg::WARP, 0);
}

void
Atari::_trackOn()
{
    logmsg(LOG_RUN, "_trackOn\n");

    msgQueue.put(Msg::TRACK, 1);
}

void
Atari::_trackOff()
{
    logmsg(LOG_RUN, "_trackOff\n");

    msgQueue.put(Msg::TRACK, 0);
}

AtariInfo
Atari::cacheInfo() const
{
    AtariInfo result = { };

    {   SYNCHRONIZED

        result.cpuProgress = cpu.clock;
        result.frame = frame;
        result.vpos = tia.getY();
        result.hpos = tia.getX();

        for (isize i = 0; i < SLOT_COUNT; i++) {

            auto &slot = result.slotInfo[i];

            slot.slot = EventSlot(i);
            slot.eventId = eventid[i];
            slot.eventName = eventName(EventSlot(i), eventid[i]);
            slot.trigger = trigger[i];

            if (trigger[i] == NEVER) continue;

            slot.triggerRel = trigger[i] - cpu.clock;

            // Events are processed at the beginning of a cycle
            auto clocks = result.hpos + 3 * (slot.triggerRel - 1);
            auto lines = result.vpos + clocks / Texture::width;

            // The current frame may be longer than usual
            auto height = tia.getTraits().height;
            auto rest = std::max(height, result.vpos + 1);

            slot.frameRel = lines < rest ? 0 : 1 + (lines - rest) / height;
            slot.vpos = lines < rest ? lines : (lines - rest) % height;
            slot.hpos = clocks % Texture::width;
        }
    }

    return result;
}

void
Atari::endFrame()
{
    frame++;

    audioPort.endFrame();
    videoPort.endFrame();
    tia.endFrame();
    mem.endFrame();
    logicAnalyzer.endFrame();
    port1.endFrame();
    port2.endFrame();
    retroShell.endFrame();
    rshShell.endFrame();
    rpcShell.endFrame();
    regressionTester.endFrame();
}

void
Atari::inspect()
{
    auto wants = [&](Class c) { return inspectionMask & 1LL << long(c); };

    if (wants(Class::Atari))        { info.record(); }
    if (wants(Class::CPU))          { cpu.info.record(); }
    if (wants(Class::Memory))       { mem.info.record(); }
    if (wants(Class::PIA))          { pia.info.record(); }
    if (wants(Class::TIA))          { tia.info.record(); tia.metrics.record(); }
    if (wants(Class::AudioPort))    { audioPort.info.record(); audioPort.metrics.record(); }
    if (wants(Class::CartPort))     { cartPort.info.record(); }
    if (wants(Class::VideoPort))    { videoPort.info.record(); }
    if (wants(Class::Joystick))     { port1.joystick.info.record(); port2.joystick.info.record(); }
    if (wants(Class::Paddle))       { port1.paddle.info.record(); port2.paddle.info.record(); }
    if (wants(Class::Keypad))       { port1.keypad.info.record(); port2.keypad.info.record(); }
    if (wants(Class::Emulator))     { emulator.info.record(); emulator.metrics.record(); }
    if (wants(Class::RetroShell))   { retroShell.info.record(); rshShell.info.record(); rpcShell.info.record(); }
    if (wants(Class::RemoteManager)) { remoteManager.info.record(); }
}

void
Atari::setAutoInspectionMask(u64 mask)
{
    inspectionMask = mask;
    if (mask) inspect();
    scheduleInspection();
}

void
Atari::scheduleInspection()
{
    if (inspectionMask) {
        scheduleRel<SLOT_INS>(Cycle(inspectionInterval * double(nativeClockFrequency())), INS_INSPECT);
    } else {
        cancel<SLOT_INS>();
    }
}

void
Atari::setSwitch(PanelSwitch s, bool value)
{
    PanelSwitchEnum::validate(s);

    panel[long(s)] = value;
    pia.updatePB();
}

void
Atari::processCommand(const Command &cmd)
{
    switch (cmd.type) {

        case Cmd::PANEL_SWITCH:

            setSwitch(PanelSwitch(cmd.value), bool(cmd.value2));
            break;

        case Cmd::INSPECTION_TARGET:

            setAutoInspectionMask(cmd.value);
            break;

        case Cmd::HARD_RESET:

            emulator.hardReset();
            break;

        case Cmd::SOFT_RESET:

            emulator.softReset();
            break;

        case Cmd::POWER_ON:

            emulator.powerOn();
            break;

        case Cmd::POWER_OFF:

            emulator.powerOff();
            break;

        case Cmd::RUN:

            emulator.run();
            break;

        case Cmd::PAUSE:

            emulator.pause();
            break;

        case Cmd::WARP_ON:

            if (cmd.value < 0 || cmd.value > 6) {
                throw CoreError(CoreError::OPT_INV_ARG, "0...6");
            }
            emulator.warpOn(isize(cmd.value));
            break;

        case Cmd::WARP_OFF:

            if (cmd.value < 0 || cmd.value > 6) {
                throw CoreError(CoreError::OPT_INV_ARG, "0...6");
            }
            emulator.warpOff(isize(cmd.value));
            break;

        case Cmd::TRACK_ON:

            if (cmd.value < 0 || cmd.value > 6) {
                throw CoreError(CoreError::OPT_INV_ARG, "0...6");
            }
            emulator.trackOn(isize(cmd.value));
            break;

        case Cmd::TRACK_OFF:

            if (cmd.value < 0 || cmd.value > 6) {
                throw CoreError(CoreError::OPT_INV_ARG, "0...6");
            }
            emulator.trackOff(isize(cmd.value));
            break;

        case Cmd::STEP_INTO:

            emulator.stepInto();
            break;

        case Cmd::STEP_OVER:

            emulator.stepOver();
            break;

        case Cmd::STEP_CYCLE:

            emulator.stepCycle();
            break;

        case Cmd::FINISH_LINE:

            emulator.finishLine();
            break;

        case Cmd::FINISH_FRAME:

            emulator.finishFrame();
            break;

        case Cmd::HALT:

            emulator.halt();
            break;

        default:
            fatalError;
    }
}

void
Atari::setFlag(u32 flag)
{
    SYNCHRONIZED

    flags |= flag;
}

void
Atari::clearFlag(u32 flag)
{
    SYNCHRONIZED

    flags &= ~flag;
}

void
Atari::loadVm(const fs::path &path, const utl::UUID &snapshot)
{
    using namespace retro::vault;

    // Check everything first, so nothing changes if this fails
    auto newRVM = std::make_unique<RVMFile>(RVMFile::Open, path);
    auto workspace = newRVM->root() / RVMFile::workspaceDir;
    auto &manifest = newRVM->getManifest();

    if (!manifest.isAtari2600()) {
        throw utl::Error(0, path.filename().string() + " does not contain an Atari 2600.");
    }
    if (snapshot && !manifest.lookupSnapshot(snapshot)) {
        throw utl::Error(0, "The requested snapshot could not be found.");
    }

    // Restore the snapshot after the workspace has been loaded
    string epilogue;
    if (snapshot) epilogue = "vm restore " + snapshot.toString() + "\n";

    adoptRVM(std::move(newRVM), "load");
    loadWorkspace(workspace, epilogue);
}

void
Atari::saveVm()
{
    hibernate(true, false);
}

void
Atari::hibernate(bool workspace, bool snapshot)
{
    auto &rvm = requireRVM();

    if (workspace) hibernateWorkspace(rvm);
    if (snapshot) storeSnapshot(rvm, Compressor::LZ4);

    // Inform the GUI
    msgQueue.put(Msg::HIBERNATED);
}

void
Atari::saveVmAs(const fs::path &path)
{
    using namespace retro::vault;

    auto target = utl::ensureExtension(path, RVMFile::suffix);

    // Saving into the current RVM is a plain save
    std::error_code ec;
    if (rvm && fs::exists(target) && fs::equivalent(target, rvm->root(), ec)) {
        saveVm();
        return;
    }

    // Creating an RVM replaces what is stored under its name
    if (fs::exists(target)) throw ImageError(ImageError::VM_EXISTS, target);

    auto newRVM = std::make_unique<RVMFile>(RVMFile::Create, target);

    try {

        auto &manifest = newRVM->getManifest();
        manifest.name = target.stem().string();
        manifest.platform = Platform::ATARI2600;

        // Take the media, snapshots and screenshots along
        if (rvm) {
            newRVM->copyMedia(*rvm);
            newRVM->copySnapshots(*rvm);
            newRVM->copyScreenshots(*rvm);
        }
        hibernateWorkspace(*newRVM);

    } catch (...) {

        // Don't leave a half-written RVM behind
        fs::remove_all(newRVM->root(), ec);
        throw;
    }

    // The new RVM is complete and becomes the machine's RVM
    adoptRVM(std::move(newRVM), "saveAs");

    // Inform the GUI
    msgQueue.put(Msg::HIBERNATED);
}

void
Atari::adoptRVM(std::unique_ptr<retro::vault::RVMFile> newRVM, const string &reason)
{
    rvm = std::move(newRVM);

    // Inform the Hub
    remoteManager.rpcServer.reportRVMSwitch(rvm->root(), rvm->getManifest().uuid.toString(), reason);

    // Inform the GUI
    msgQueue.put(Msg::RVM_CHANGED);
}

retro::vault::RVMFile &
Atari::requireRVM()
{
    if (!rvm) throw utl::Error(0, "The machine has not been saved to a virtual machine file.");
    return *rvm;
}

void
Atari::loadWorkspace(const fs::path &path, const string &epilogue)
{
    std::stringstream ss;

    // Set the search path to the workspace directoy
    host.setSearchPath(path);

    // Assemble the setup script
    try {

        // Power off the console to make it configurable
        ss << "\n";
        ss << "try { workspace init }";
        ss << "\n";

        // Read the config script
        if (fs::exists(path / "config.retrosh")) {

            std::ifstream script(path / "config.retrosh");
            if (!script) throw IOError(IOError::FILE_CANT_READ, path / "config.retrosh");
            ss << string { std::istreambuf_iterator<char>(script), {} };
        }

        // Power on the console with the new configuration
        ss << "\n";
        ss << "try { workspace activate }";

        // Run the epilogue on the loaded machine
        if (!epilogue.empty()) ss << "\n" << epilogue;

    } catch (std::exception &exc) {

        printf("Error: %s\n", exc.what());
        throw;
    }

    /* Execute the setup script. If a shell command has loaded the workspace
     * (e.g., in a script), it runs next, before the remaining commands. These
     * then run on the loaded machine. Prepending reverses the order.
     */
    if (retroShell.isExecuting()) {

        retroShell.asyncExecScript(ss, false);
        retroShell.asyncExec("commander", false);

    } else {

        retroShell.asyncExec("commander");
        retroShell.asyncExecScript(ss);
    }
}

void
Atari::saveSnapshot(Compressor compressor)
{
    storeSnapshot(requireRVM(), compressor);
}

void
Atari::setSnapshotLimit(isize limit)
{
    if (limit < 1) throw utl::Error(0, "The snapshot limit must be at least 1.");
    snapshotLimit = limit;
}

void
Atari::removeSnapshot(const utl::UUID &uuid)
{
    auto &rvm = requireRVM();

    // Refuse before the manifest is touched
    rvm.requireWritable();

    // persist() deletes the files that are no longer referenced
    rvm.getManifest().removeSnapshot(uuid);
    rvm.persist();
    reportRVMChange(rvm, "snapshots");
}

void
Atari::hibernateWorkspace(retro::vault::RVMFile &rvm)
{
    updateWorkspace(rvm);
    rvm.persist();
    reportRVMChange(rvm, "workspace");
}

utl::UUID
Atari::storeSnapshot(retro::vault::RVMFile &rvm, Compressor compressor)
{
    auto uuid = updateSnapshot(rvm, compressor);
    rvm.persist();
    reportRVMChange(rvm, "snapshot", uuid);
    msgQueue.put(Msg::SNAPSHOT_SAVED);

    return uuid;
}

utl::UUID
Atari::saveScreenshot(const u8 *data, isize size, const string &extension)
{
    auto &rvm = requireRVM();

    auto info = rvm.addScreenshot(data, size, extension);
    reportRVMChange(rvm, "screenshot", info.uuid);

    return info.uuid;
}

void
Atari::removeScreenshot(const utl::UUID &uuid)
{
    auto &rvm = requireRVM();

    rvm.removeScreenshot(uuid);
    reportRVMChange(rvm, "screenshot", uuid);
}

void
Atari::writeWorkspace(const fs::path &path)
{
    std::stringstream ss;

    // If a file with the specified name exists, delete it
    if (fs::exists(path) && !fs::is_directory(path)) fs::remove(path);

    // Create the directory if necessary
    if (!fs::exists(path)) fs::create_directories(path);

    // Prepare the config script
    auto now = std::time(nullptr);
    auto local = utl::Time::local(now);
    ss << "# Workspace setup (" << std::put_time(&local, "%c") << ")\n";
    ss << "# Generated with Tiara " << Atari::build() << "\n";

    /* The cartridge comes first. Attaching it chooses the TV standard and the
     * controllers, which the configuration below may override.
     */
    if (cartPort.hasCartridge()) {

        ss << "\n# Cartridge\n\n";
        ss << "try { cartridge attach \"" << cartPort.exportCartridge(path) << "\" }\n";
    }

    // Dump the current config
    ss << "\n";
    exportConfig(ss, false, workspaceExclusions);

    // Dump the switch positions (except the ones that are buttons)
    ss << "# Console switches\n\n";
    for (auto s : { PanelSwitch::COLOR, PanelSwitch::DIFF_A, PanelSwitch::DIFF_B }) {
        ss << "try { switch " << PanelSwitchEnum::key(s) << " " << int(getSwitch(s)) << " }\n";
    }

    // Add a preview image
    try { savePicture(path / "preview.png"); } catch (...) { }

    // Write the script into the workspace bundle
    std::ofstream file(path / "config.retrosh");
    file << ss.str();
    if (!file) throw IOError(IOError::FILE_CANT_WRITE, path / "config.retrosh");
}

void
Atari::updateWorkspace(retro::vault::RVMFile &rvm)
{
    using namespace retro::vault;

    // Refuse before the old workspace is removed
    rvm.requireWritable();

    auto folder = rvm.root() / RVMFile::workspaceDir;
    fs::remove_all(folder);
    writeWorkspace(folder);

    rvm.getManifest().screenshot = "preview.png";
}

utl::UUID
Atari::updateSnapshot(retro::vault::RVMFile &rvm, Compressor compressor)
{
    using namespace retro::vault;

    // Refuse before files are written
    rvm.requireWritable();

    /* Bring the snapshot folder into being. Nothing else creates it, and the
     * first snapshot of an RVM is exactly the case where it is not there yet.
     */
    auto folder = rvm.root() / RVMFile::snapshotDir;
    fs::create_directories(folder);

    SnapshotInfo info {};
    info.version    = snapshotVersion();
    info.platform   = Platform::ATARI2600;
    info.created    = time(nullptr);
    info.modified   = info.created;

    // Give the files a unique name
    const auto name = utl::UUID::v4().toString();
    info.screenshot = fs::path(name + ".png");
    info.binary     = fs::path(name + ".tiasnap");
    info.uuid       = rvm.snapshotUUID(info.binary);

    // Take the screenshot and the snapshot, both of the same moment
    savePicture(folder / info.screenshot);
    Snapshot(*this, compressor).writeToFile(folder / info.binary);

    // Make room by deleting the oldest snapshots (persist() removes their files)
    auto &manifest = rvm.getManifest();
    manifest.appendSnapshot(info);
    manifest.snapshots.shrink(snapshotLimit);

    return info.uuid;
}

void
Atari::reloadManifest()
{
    if (!rvm) return;

    rvm->readManifest();

    // Inform the GUI (but not the Hub, which has asked for this)
    msgQueue.put(Msg::RVM_UPDATED);
}

void
Atari::reportRVMChange(const retro::vault::RVMFile &changed,
                         const string &kind, const utl::UUID &uuid)
{
    if (&changed == rvm.get()) {
        remoteManager.rpcServer.reportRVMChange(kind, uuid ? uuid.toString() : "");
        msgQueue.put(Msg::RVM_UPDATED);
    }
}

bool
Atari::isWorkspaceOption(Opt opt)
{
    bool result = false;

    configurableWalk([&](ConfigurableComponent *c) {
        for (auto &o : c->getOptions()) {
            if (o == opt && c->exportsConfig(workspaceExclusions)) result = true;
        }
    });
    return result;
}

void
Atari::initWorkspace()
{
    /* This function is called at the beginning of a workspace script */

    /* Start from the factory configuration. A workspace script sets all
     * options, except those that did not exist when it was written. These
     * take the values that reproduce the machine of that time. The user's
     * defaults, or what the previous machine used, would not.
     */
    emulator.revertToFactoryConfig(workspaceExclusions);

    // Remove what the script doesn't mention
    cartPort.detachCartridge();
    for (auto &it : panel) it = false;
    pia.updatePB();
}

void
Atari::activateWorkspace()
{
    /* This function is called at the end of a workspace script */

    emulator.run();
    msgQueue.put(Msg::WORKSPACE_LOADED);
}

std::unique_ptr<Snapshot>
Atari::takeSnapshot(Compressor compressor)
{
    // Take the snapshot
    auto result = make_unique<Snapshot>(*this);

    // Compress the snapshot if requested
    result->compress(compressor);

    return result;
}

void
Atari::loadSnapshot(const fs::path &path)
{
    try {

        loadSnapshot(Snapshot(path));

    } catch (...) {

        // Inform the GUI (the exception is also passed on to the caller)
        msgQueue.put(Msg::SNAPSHOT_RESTORED, std::current_exception());
        throw;
    }
}

void
Atari::loadSnapshot(const utl::UUID &uuid)
{
    fs::path path;

    try {

        auto &rvm = requireRVM();

        auto *info = rvm.getManifest().lookupSnapshot(uuid);
        if (!info) throw utl::Error(0, "The requested snapshot could not be found.");

        path = rvm.root() / retro::vault::RVMFile::snapshotDir / info->binary;

    } catch (...) {

        // Inform the GUI (the exception is also passed on to the caller)
        msgQueue.put(Msg::SNAPSHOT_RESTORED, std::current_exception());
        throw;
    }

    loadSnapshot(path);
}

void
Atari::loadSnapshot(const Snapshot &snapshot)
{
    // Make a copy so we can modify the snapshot
    Snapshot snap(snapshot);

    // Uncompress the snapshot
    snap.uncompress();

    try {

        // Restore the saved state
        loadState(snap.getSnapshotData());

    } catch (...) {

        /* If we reach this point, the emulator has been put into an
         * inconsistent state due to corrupted snapshot data. We cannot
         * continue emulation, because it would likely crash the
         * application. Because we cannot revert to the old state either,
         * we perform a hard reset to eliminate the inconsistency.
         */
        emulator.put(Command(Cmd::HARD_RESET));
        throw;
    }

    // Inform the GUI
    msgQueue.put(Msg::VIDEO_FORMAT, i64(tia.getConfig().revision));
    msgQueue.put(Msg::SNAPSHOT_RESTORED);
}

void
Atari::saveSnapshot(const fs::path &path, Compressor compressor)
{
    Snapshot(*this, compressor).writeToFile(path);
}

void
Atari::savePicture(const fs::path &path) const
{
    auto png = encodePicture();

    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char *>(png.data()), std::streamsize(png.size()));
    if (!file) throw IOError(IOError::FILE_CANT_WRITE, path);
}

std::vector<u8>
Atari::encodePicture() const
{
    auto &traits = tia.getTraits();
    auto &texture = videoPort.getTexture();

    /* The pixels of the TIA are wider than high. Enlarge the picture such that
     * it has about the right proportions when it is displayed with square
     * pixels: 5:3 on a 60 Hz TV and 2:1 on a 50 Hz TV.
     */
    const isize sx = traits.fps == 50 ? 4 : 5;
    const isize sy = traits.fps == 50 ? 2 : 3;

    const isize width  = VISIBLE_PIXELS * sx;
    const isize height = traits.visibleHeight;
    std::vector<Texel> picture(usize(width * height));

    for (isize y = 0; y < height; y++) {

        auto *src = texture.pixels.ptr + (traits.firstVisibleLine + y) * Texture::width + FIRST_VISIBLE_PIXEL;
        for (isize x = 0; x < width; x++) picture[usize(y * width + x)] = src[x / sx];
    }

    auto format = static_cast<utl::TexelFormat>(host.getConfig().texFormat);
    return utl::encodePNG(picture.data(), width, height, width, sy, format);
}

u32
Atari::random()
{
    return random(u32(cpu.clock));
}

u32
Atari::random(u32 seed)
{
    // Parameters for the Linear Congruential Generator (LCG)
    u64 a = 1664525;
    u64 c = 1013904223;
    u64 m = 1LL << 32;

    // Apply the LCG formula
    return u32((a * seed + c) % m);
}

}
