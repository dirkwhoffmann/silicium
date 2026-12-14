// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Si2600TIAController.h"
#include "AtariController.h"
#include <QColor>

using namespace tiara;

Si2600TIAController::Si2600TIAController(AtariController *parent)
    : Si2600InspectorController(parent)
{

}

void
Si2600TIAController::refreshData()
{
    m_info = AtariController::core().getTIAInfo();
    m_audio = AtariController::core().getAudioMetrics();
    m_lockMask = AtariController::core().get(Opt::TIA_REG_LOCK);
    m_watchMask = AtariController::core().get(Opt::TIA_REG_WATCH);

    emit tiaChanged();
}

// Converts the upper four bits of a motion register to a signed number
static int
motion(int value)
{
    return (value >> 4) - (value & 0x80 ? 16 : 0);
}

QVariantList
Si2600TIAController::colors() const
{
    QVariantList result;

    auto add = [&](const QString &name, long nr) {

        // The colors are delivered in the texture format (ARGB)
        auto color = QColor::fromRgb(QRgb(AtariController::core().getColor(reg(nr) >> 1)));
        result.append(QVariantMap { { "name", name }, { "value", reg(nr) }, { "color", color } });
    };
    add(tr("Player 1"), TIA_COLUP0);
    add(tr("Player 2"), TIA_COLUP1);
    add(tr("Playfield"), TIA_COLUPF);
    add(tr("Background"), TIA_COLUBK);

    return result;
}

QVariantList
Si2600TIAController::players() const
{
    static const char *copies[8] = {

        "One copy", "Two copies (close)", "Two copies (medium)", "Three copies (close)",
        "Two copies (wide)", "Double size", "Three copies (medium)", "Quadruple size"
    };

    QVariantList result;
    for (int i = 0; i < 2; i++) {

        result.append(QVariantMap {
            { "graphics", reg(TIA_GRP0 + i) },
            { "motion", motion(reg(TIA_HMP0 + i)) },
            { "copies", copies[reg(TIA_NUSIZ0 + i) & 0x07] },
            { "reflect", bool(reg(TIA_REFP0 + i) & 0x08) },
            { "delay", bool(reg(TIA_VDELP0 + i) & 0x01) }
        });
    }
    return result;
}

QVariantList
Si2600TIAController::missiles() const
{
    QVariantList result;
    for (int i = 0; i < 2; i++) {

        result.append(QVariantMap {
            { "enabled", bool(reg(TIA_ENAM0 + i) & 0x02) },
            { "motion", motion(reg(TIA_HMM0 + i)) },
            { "size", 1 << ((reg(TIA_NUSIZ0 + i) >> 4) & 0x03) },
            { "locked", bool(reg(TIA_RESMP0 + i) & 0x02) }
        });
    }
    return result;
}

QVariantMap
Si2600TIAController::ball() const
{
    return {
        { "enabled", bool(reg(TIA_ENABL) & 0x02) },
        { "motion", motion(reg(TIA_HMBL)) },
        { "size", 1 << ((reg(TIA_CTRLPF) >> 4) & 0x03) },
        { "delay", bool(reg(TIA_VDELBL) & 0x01) }
    };
}

QVariantMap
Si2600TIAController::playfield() const
{
    return {
        { "pf0", reg(TIA_PF0) },
        { "pf1", reg(TIA_PF1) },
        { "pf2", reg(TIA_PF2) },
        { "reflect", bool(reg(TIA_CTRLPF) & 0x01) },
        { "score", bool(reg(TIA_CTRLPF) & 0x02) },
        { "priority", bool(reg(TIA_CTRLPF) & 0x04) }
    };
}

QVariantList
Si2600TIAController::collisions() const
{
    static const struct { const char *name; long reg; int bit; } table[] = {

        { "M0 - P1", TIA_CXM0P,  7 }, { "M0 - P0", TIA_CXM0P,  6 },
        { "M1 - P0", TIA_CXM1P,  7 }, { "M1 - P1", TIA_CXM1P,  6 },
        { "P0 - PF", TIA_CXP0FB, 7 }, { "P0 - BL", TIA_CXP0FB, 6 },
        { "P1 - PF", TIA_CXP1FB, 7 }, { "P1 - BL", TIA_CXP1FB, 6 },
        { "M0 - PF", TIA_CXM0FB, 7 }, { "M0 - BL", TIA_CXM0FB, 6 },
        { "M1 - PF", TIA_CXM1FB, 7 }, { "M1 - BL", TIA_CXM1FB, 6 },
        { "BL - PF", TIA_CXBLPF, 7 },
        { "P0 - P1", TIA_CXPPMM, 7 }, { "M0 - M1", TIA_CXPPMM, 6 }
    };

    QVariantList result;
    for (auto &entry : table) {
        result.append(QVariantMap { { "name", entry.name }, { "state", bool(reg(entry.reg) >> entry.bit & 1) } });
    }
    return result;
}

QVariantList
Si2600TIAController::inputs() const
{
    QVariantList result;
    for (int i = 0; i < 6; i++) {

        result.append(QVariantMap { { "name", QString("INPT%1").arg(i) }, { "state", bool(reg(TIA_INPT0 + i) & 0x80) } });
    }
    return result;
}

QVariantList
Si2600TIAController::channels() const
{
    QVariantList result;
    for (int i = 0; i < 2; i++) {

        result.append(QVariantMap {
            { "control", reg(TIA_AUDC0 + i) },
            { "frequency", reg(TIA_AUDF0 + i) },
            { "volume", reg(TIA_AUDV0 + i) }
        });
    }
    return result;
}

QVariantList
Si2600TIAController::registers() const
{
    QVariantList result;
    for (int i = 0; i < registerCount(); i++) {

        result.append(QVariantMap {
            { "name", TIARegisterEnum::key(TIARegister(i)) },
            { "value", reg(i) },
            { "locked", bool(m_lockMask >> i & 1) },
            { "watched", bool(m_watchMask >> i & 1) }
        });
    }
    return result;
}

void
Si2600TIAController::toggleLock(int nr)
{
    if (nr < 0 || nr >= registerCount()) return;

    m_lockMask ^= 1LL << nr;
    AtariController::core().setAsync(Opt::TIA_REG_LOCK, m_lockMask);
    emit tiaChanged();
}

void
Si2600TIAController::toggleWatch(int nr)
{
    if (nr < 0 || nr >= registerCount()) return;

    m_watchMask ^= 1LL << nr;
    AtariController::core().setAsync(Opt::TIA_REG_WATCH, m_watchMask);
    emit tiaChanged();
}
