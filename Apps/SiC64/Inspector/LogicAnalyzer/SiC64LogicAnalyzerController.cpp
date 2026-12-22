// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "SiC64LogicAnalyzerController.h"
#include "SiC64Controller.h"

using vc64::Opt;
using vc64::Probe;

const std::vector<SiC64LogicAnalyzerController::Preset> SiC64LogicAnalyzerController::presets = {

    { "None",               Probe::NONE },
    { "Memory",             Probe::MEMORY },
    { nullptr,              Probe::NONE },
    { "IRQ",                Probe::IRQ },
    { "NMI",                Probe::NMI },
    { "RDY",                Probe::RDY },
    { "BA",                 Probe::BA },
    { "AEC",                Probe::AEC },
    { "Bad Line",           Probe::BADLINE },
    { "R/W",                Probe::RW },
    { nullptr,              Probe::NONE },
    { "VIC Control 1",      Probe::MEMORY, 0xD011 },
    { "VIC Raster",         Probe::MEMORY, 0xD012 },
    { "VIC Control 2",      Probe::MEMORY, 0xD016 },
    { "VIC Memory Setup",   Probe::MEMORY, 0xD018 },
    { "VIC IRQ Flags",      Probe::MEMORY, 0xD019 },
    { "VIC IRQ Mask",       Probe::MEMORY, 0xD01A },
    { "VIC Border Color",   Probe::MEMORY, 0xD020 },
    { "VIC Background",     Probe::MEMORY, 0xD021 },
    { nullptr,              Probe::NONE },
    { "SID Oscillator 3",   Probe::MEMORY, 0xD41B },
    { "SID Envelope 3",     Probe::MEMORY, 0xD41C },
    { nullptr,              Probe::NONE },
    { "CIA1 Port A",        Probe::MEMORY, 0xDC00 },
    { "CIA1 Port B",        Probe::MEMORY, 0xDC01 },
    { "CIA1 Timer A Lo",    Probe::MEMORY, 0xDC04 },
    { "CIA1 Timer A Hi",    Probe::MEMORY, 0xDC05 },
    { "CIA2 Port A",        Probe::MEMORY, 0xDD00 },
    { "CIA2 Port B",        Probe::MEMORY, 0xDD01 },
    { nullptr,              Probe::NONE },
    { "Processor Port",     Probe::MEMORY, 0x0001 }
};

SiC64LogicAnalyzerController::SiC64LogicAnalyzerController(SiC64Controller *parent)
    : SiC64InspectorController(parent)
{
    // Record the signals while the panel is open
    connect(this, &SiC64InspectorController::activeChanged, this, [this]() {
        SiC64Controller::core().setAsync(Opt::LA_CONNECT, isActive());
    });
}

QVariantList
SiC64LogicAnalyzerController::presetModel() const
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
SiC64LogicAnalyzerController::selectPreset(int channel, int index)
{
    if (index < 0 || index >= int(presets.size()) || !presets[index].name) return;

    connectProbe(channel, presets[index].probe, presets[index].addr);
}

int
SiC64LogicAnalyzerController::presetIndex(int channel) const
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
SiC64LogicAnalyzerController::probeAddress(int channel) const
{
    if (probe(channel) != Probe::MEMORY) return "";
    return QString("%1").arg(address(channel), 4, 16, QChar('0')).toUpper();
}

void
SiC64LogicAnalyzerController::selectAddress(int channel, const QString &hex)
{
    bool ok = false;
    auto addr = hex.toUShort(&ok, 16);
    if (ok) connectProbe(channel, Probe::MEMORY, addr);
}

Probe
SiC64LogicAnalyzerController::probe(int channel)
{
    return Probe(SiC64Controller::core().get(Opt(long(Opt::LA_PROBE0) + channel)));
}

int
SiC64LogicAnalyzerController::address(int channel)
{
    return int(SiC64Controller::core().get(Opt(long(Opt::LA_ADDR0) + channel)));
}

void
SiC64LogicAnalyzerController::connectProbe(int channel, Probe probe, int addr)
{
    if (channel < 0 || channel >= vc64::LA_CHANNEL_COUNT) return;

    auto &core = SiC64Controller::core();
    if (addr >= 0) core.setAsync(Opt(long(Opt::LA_ADDR0) + channel), addr);
    core.setAsync(Opt(long(Opt::LA_PROBE0) + channel), (i64)probe);
}
