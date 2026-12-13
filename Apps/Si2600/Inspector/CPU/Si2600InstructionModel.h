// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include <QAbstractListModel>
#include <QVector>

//
// List model backing Si2600CPUDasmView's disassembly table. Kept as a single,
// long-lived instance so QML's ListView never sees the model identity
// change -- refreshData() calls setRows() on every tick, which updates the
// existing rows in place (dataChanged) instead of tearing the model down and
// rebuilding it, so the view's scroll position is never disturbed.
//

class Si2600InstructionModel : public QAbstractListModel {

    Q_OBJECT

  public:

    struct Row {

        int addrValue = 0;
        QString addr;
        QString bytes;
        QString instr;
        int breakpoint = 0;
        bool isPC = false;
    };

    enum Role {

        AddrValueRole = Qt::UserRole + 1,
        AddrRole,
        // Note: exposed to QML as "bytes", not "data" -- Item already has a
        // default "data" property (its children list), which would shadow a
        // role named "data" on any Item-based delegate.
        BytesRole,
        InstrRole,
        BreakpointRole,
        IsPCRole
    };

    explicit Si2600InstructionModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setRows(const QVector<Row> &rows);

  private:

    QVector<Row> m_rows;
};
