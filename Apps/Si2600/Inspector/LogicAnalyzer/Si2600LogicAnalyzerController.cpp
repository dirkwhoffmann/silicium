// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Si2600LogicAnalyzerController.h"
#include "Si2600Controller.h"

using tiara::Opt;
using tiara::Probe;

const std::vector<Si2600LogicAnalyzerController::Preset> Si2600LogicAnalyzerController::presets = {

    { "None",       Probe::NONE },
    { "Memory",     Probe::MEMORY },
    { nullptr,      Probe::NONE },
    { "PHI1",       Probe::PHI1 },
    { "PHI2",       Probe::PHI2 },
    { "RDY",        Probe::RDY },
    { "SEC",        Probe::SEC },
    { "SEC latch",  Probe::SECL },
    { "HMC",        Probe::HMC },
    { "HBLANK",     Probe::HBLANK },
    { "VBLANK",     Probe::VBLANK },
    { "VSYNC",      Probe::VSYNC },
    { nullptr,      Probe::NONE },
    { "Playfield",  Probe::PF },
    { "Ball",       Probe::BL },
    { "Missile 0",  Probe::M0 },
    { "Missile 1",  Probe::M1 },
    { "Player 0",   Probe::P0 },
    { "Player 1",   Probe::P1 },
    { nullptr,      Probe::NONE },
    { "CXM0P",      Probe::MEMORY, 0x00 },
    { "CXM1P",      Probe::MEMORY, 0x01 },
    { "CXP0FB",     Probe::MEMORY, 0x02 },
    { "CXP1FB",     Probe::MEMORY, 0x03 },
    { "CXM0FB",     Probe::MEMORY, 0x04 },
    { "CXM1FB",     Probe::MEMORY, 0x05 },
    { "CXBLPF",     Probe::MEMORY, 0x06 },
    { "CXPPMM",     Probe::MEMORY, 0x07 },
    { "INPT0",      Probe::MEMORY, 0x08 },
    { "INPT1",      Probe::MEMORY, 0x09 },
    { "INPT2",      Probe::MEMORY, 0x0A },
    { "INPT3",      Probe::MEMORY, 0x0B },
    { "INPT4",      Probe::MEMORY, 0x0C },
    { "INPT5",      Probe::MEMORY, 0x0D },
    { nullptr,      Probe::NONE },
    { "SWCHA",      Probe::MEMORY, 0x280 },
    { "SWCHB",      Probe::MEMORY, 0x282 },
    { "INTIM",      Probe::MEMORY, 0x284 },
    { "INSTAT",     Probe::MEMORY, 0x285 }
};

Si2600LogicAnalyzerController::Si2600LogicAnalyzerController(Si2600Controller *parent)
    : Si2600InspectorController(parent)
{
    // Record the signals while the panel is open
    connect(this, &Si2600InspectorController::activeChanged, this, [this]() {
        Si2600Controller::core().setAsync(Opt::LA_CONNECT, isActive());
    });
}

QVariantList
Si2600LogicAnalyzerController::presetModel() const
{
    QVariantList result;

    for (auto &preset : presets) {

        result << QVariantMap {

            { "name", QString(preset.name) },
            { "separator", preset.name == nullptr },
            { "hasAddress", preset.probe == Probe::NONE || preset.probe == Probe::MEMORY }
        };
    }
    return result;
}

void
Si2600LogicAnalyzerController::selectPreset(int channel, int index)
{
    if (index < 0 || index >= int(presets.size()) || !presets[index].name) return;

    connectProbe(channel, presets[index].probe, presets[index].addr);
}

int
Si2600LogicAnalyzerController::presetIndex(int channel) const
{
    auto find = [&](int addr) {

        for (int i = 0; i < int(presets.size()); i++) {
            if (presets[i].name && presets[i].probe == probe(channel) && presets[i].addr == addr) return i;
        }
        return -1;
    };

    // Fall back to the entry for arbitrary addresses
    auto result = probe(channel) == Probe::MEMORY ? find(address(channel)) : -1;
    return result >= 0 ? result : find(-1);
}

QString
Si2600LogicAnalyzerController::probeAddress(int channel) const
{
    if (probe(channel) != Probe::MEMORY) return "";
    return QString("%1").arg(address(channel), 4, 16, QChar('0')).toUpper();
}

void
Si2600LogicAnalyzerController::selectAddress(int channel, const QString &hex)
{
    bool ok = false;
    auto addr = hex.toUShort(&ok, 16);
    if (ok) connectProbe(channel, Probe::MEMORY, addr);
}

Probe
Si2600LogicAnalyzerController::probe(int channel)
{
    return Probe(Si2600Controller::core().get(Opt(long(Opt::LA_PROBE0) + channel)));
}

int
Si2600LogicAnalyzerController::address(int channel)
{
    return int(Si2600Controller::core().get(Opt(long(Opt::LA_ADDR0) + channel)));
}

void
Si2600LogicAnalyzerController::connectProbe(int channel, Probe probe, int addr)
{
    if (channel < 0 || channel >= tiara::LA_CHANNEL_COUNT) return;

    auto &core = Si2600Controller::core();
    if (addr >= 0) core.setAsync(Opt(long(Opt::LA_ADDR0) + channel), addr);
    core.setAsync(Opt(long(Opt::LA_PROBE0) + channel), (i64)probe);
}
