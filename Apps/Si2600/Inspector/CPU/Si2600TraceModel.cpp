// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Si2600TraceModel.h"

Si2600TraceModel::Si2600TraceModel(QObject *parent)
    : QAbstractListModel(parent)
{

}

int
Si2600TraceModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_rows.size());
}

QVariant
Si2600TraceModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size()) return {};

    auto &row = m_rows.at(index.row());

    switch (role) {

        case AddrValueRole: return row.addrValue;
        case AddrRole:      return row.addr;
        case FlagsRole:     return row.flags;
        case InstrRole:     return row.instr;
        default:            return {};
    }
}

QHash<int, QByteArray>
Si2600TraceModel::roleNames() const
{
    return {
        { AddrValueRole, "addrValue" },
        { AddrRole, "addr" },
        { FlagsRole, "flags" },
        { InstrRole, "instr" }
    };
}

void
Si2600TraceModel::setRows(const QVector<Row> &rows)
{
    if (rows.size() != m_rows.size()) {

        beginResetModel();
        m_rows = rows;
        endResetModel();
        return;
    }

    m_rows = rows;

    if (!m_rows.isEmpty()) {
        emit dataChanged(index(0), index(int(m_rows.size()) - 1));
    }
}
