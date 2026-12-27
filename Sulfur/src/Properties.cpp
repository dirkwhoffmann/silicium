// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Properties.h"

void
Properties::assign(QObject *object, const QString &name, const QVariant &value) const
{
    if (object) object->setProperty(name.toUtf8().constData(), value);
}
