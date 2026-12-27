// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Si2600MemoryController.h"
#include "Si2600Controller.h"

using namespace tiara;

Si2600MemoryController::Si2600MemoryController(Si2600Controller *parent)
    : Si2600InspectorController(parent), m_rowModel(this)
{

}

QString
Si2600MemoryController::nameForType(int type)
{
    switch (MemType(type)) {

        case MemType::TIA:  return "TIA";
        case MemType::PIA:  return "PIA";
        case MemType::RAM:  return "RAM";
        case MemType::CART: return "Cartridge";
        default:            return "Unmapped";
    }
}

QColor
Si2600MemoryController::colorForType(int type)
{
    switch (MemType(type)) {

        case MemType::TIA:  return QColor(0xFF, 0x99, 0x99);
        case MemType::PIA:  return QColor(0x99, 0xFF, 0xFF);
        case MemType::RAM:  return QColor(0x99, 0xFF, 0x99);
        case MemType::CART: return QColor(0xCC, 0x99, 0xFF);
        default:            return QColor(0x80, 0x80, 0x80);
    }
}

QVariantList
Si2600MemoryController::blocks() const
{
    QVariantList result;

    for (int i = 0; i < numBlocks; i++) {

        // A block consists of four pieces. Show the types that occur
        QStringList names;
        QVariantList colors;

        for (int j = 0; j < blockSize / 128; j++) {

            auto type = int(m_info.source[i * (blockSize / 128) + j]);
            if (!names.contains(nameForType(type))) names.append(nameForType(type));
            colors.append(colorForType(type));
        }

        result.append(QVariantMap {
            { "nr", i },
            { "addr", formatNumber(i * blockSize, 4) },
            { "name", names.join(", ") },
            { "colors", colors }
        });
    }
    return result;
}

void
Si2600MemoryController::refreshData()
{
    auto &core = Si2600Controller::core();

    m_info = core.mem.getInfo();
    m_bank = int(core.getBank());

    auto base = m_displayedBlock * blockSize;
    auto bytes = core.readMemory(u16(base), blockSize);

    QVector<Si2600MemDumpModel::Row> rows;

    for (int i = 0; i < blockSize; i += 16) {

        Si2600MemDumpModel::Row row;
        row.addr = formatNumber(base + i, 4);

        for (int j = 0; j < 16; j++) {

            auto value = bytes[size_t(i + j)];
            auto number = parent->isHex() ?
                QString("%1").arg(value, 2, 16, QChar('0')).toUpper() :
                QString("%1").arg(value, 3, 10, QChar(' '));

            row.hex += (j == 0 ? "" : j == 8 ? "  " : " ") + number;
            row.ascii += value >= 32 && value < 127 ? QChar(value) : QChar('.');
        }
        rows.append(row);
    }

    m_rowModel.setRows(rows);
    emit memChanged();
}

void
Si2600MemoryController::setDisplayedBlock(int value)
{
    value = qBound(0, value, numBlocks - 1);

    if (m_displayedBlock != value) {

        m_displayedBlock = value;
        refresh();
    }
}

void
Si2600MemoryController::jumpToAddress(int addr)
{
    if (addr < 0 || addr > 0xFFFF) return;

    // Only 13 address lines are connected
    addr &= 0x1FFF;
    setDisplayedBlock(addr / blockSize);

    m_selectedRow = (addr % blockSize) / 16;
    m_selectRevision++;
    emit selectionChanged();
}

void
Si2600MemoryController::jumpToType(int memType)
{
    for (int i = 0; i < 64; i++) {

        if (int(m_info.source[i]) == memType) {

            jumpToAddress(i * 128);
            return;
        }
    }
}
