// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QVariant>

/* Exposed to QML as the "Properties" singleton.
 *
 * Assigning a property in QML destroys the binding it carries. A control that
 * changes one of its own properties when the user operates it would thus cut
 * itself off from the value the caller has bound to that property. An
 * assignment from C++ leaves the binding alone: the property shows the new
 * value, and still follows its source afterwards.
 */
class Properties : public QObject {

    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

  public:

    explicit Properties(QObject *parent = nullptr) : QObject(parent) { }

    // Assigns a value to a property without destroying the property's binding
    Q_INVOKABLE void assign(QObject *object, const QString &name, const QVariant &value) const;
};
