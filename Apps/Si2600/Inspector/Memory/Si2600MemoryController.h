// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "Inspector/Si2600InspectorController.h"
#include "Si2600MemDumpModel.h"
#include "Tiara.h"
#include <QVariantList>
#include <QColor>

/* Controller of the memory inspector. The 13 address lines of the CPU select
 * one of 8192 addresses. They are shown in blocks of 512 bytes, the way they
 * are seen by the CPU.
 */
class Si2600MemoryController : public Si2600InspectorController {

    Q_OBJECT

  public:

    static constexpr int numBlocks = 16;
    static constexpr int blockSize = 512;

  private:

    int m_displayedBlock = 8;

    // Row to be highlighted after a jump. The revision changes with each jump,
    // so a jump to the same row is noticed, too.
    int m_selectedRow = -1;
    int m_selectRevision = 0;

    tiara::MemInfo m_info { };
    int m_bank = 0;
    Si2600MemDumpModel m_rowModel;

  public:

    explicit Si2600MemoryController(Si2600Controller *parent = nullptr);

    Q_PROPERTY(int displayedBlock READ displayedBlock WRITE setDisplayedBlock NOTIFY memChanged)
    Q_PROPERTY(int selectedRow READ selectedRow NOTIFY selectionChanged)
    Q_PROPERTY(int selectRevision READ selectRevision NOTIFY selectionChanged)

    // Address, name, and color of all blocks
    Q_PROPERTY(QVariantList blocks READ blocks NOTIFY memChanged)
    Q_PROPERTY(QObject *rows READ rows CONSTANT)

    // Number of the selected cartridge bank
    Q_PROPERTY(int bank READ bank NOTIFY memChanged)

    int displayedBlock() const { return m_displayedBlock; }
    void setDisplayedBlock(int value);

    // Shows an address or the first block that contains a memory type
    Q_INVOKABLE void jumpToAddress(int addr);
    Q_INVOKABLE void jumpToType(int memType);

    Q_INVOKABLE static QString nameForType(int type);
    Q_INVOKABLE static QColor colorForType(int type);

  protected:

    void refreshData() override;

  private:

    int selectedRow() const { return m_selectedRow; }
    int selectRevision() const { return m_selectRevision; }
    QVariantList blocks() const;
    QObject *rows() { return &m_rowModel; }
    int bank() const { return m_bank; }

  signals:

    void memChanged();
    void selectionChanged();
};
