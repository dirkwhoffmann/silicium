// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "Tiara.h"
#include "Controller.h"
#include "utl/common.h"
#include "utl/chrono/Time.h"
#include <optional>

class Si2600Controller;

/* Base class of the inspector controllers.
 *
 * An inspector window sets the active flag as long as it is open. While the
 * flag is set, the data is refreshed periodically. Derived classes override
 * refreshData() to read what they show.
 */
class Si2600InspectorController : public Controller {

    Q_OBJECT

  public:

    // The source the CPU inspector uses to request track mode from the core
    static constexpr isize trackSource = 0;

  protected:

    Si2600Controller *parent = nullptr;

    bool m_active = false;

    /* Number of inspector panels on screen. Like vAmiga, the emulator records
     * snapshots of all components (auto inspection) as long as one is open.
     */
    static inline int numActive = 0;

    // Current frame, line, and cycle (frame:vpos:hpos)
    QString m_beamPosition;

    // The beam trap shown in the "Break at" controls of the toolbar
    bool m_breakAtEnabled = false;
    int m_breakAtLine = 100;
    int m_breakAtCycle = 0;

    // Time of the latest refresh
    utl::Time lastRefresh = 0;

  public:

    explicit Si2600InspectorController(Si2600Controller *parent = nullptr);

    // Called once per rendered frame
    void tick();

    // Updates everything that is shown
    void refresh();

    Q_PROPERTY(bool active READ isActive WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(QString beamPosition READ beamPosition NOTIFY beamPositionChanged)

    Q_PROPERTY(bool breakAtEnabled READ breakAtEnabled NOTIFY breakAtChanged)
    Q_PROPERTY(QString breakAtLine READ breakAtLine NOTIFY breakAtChanged)
    Q_PROPERTY(QString breakAtCycle READ breakAtCycle NOTIFY breakAtChanged)

    // Turns the trap on or off. It is created at the given position if missing
    Q_INVOKABLE void enableBreakAt(bool value, const QString &line, const QString &cycle);

    // Moves the trap. An invalid position is ignored
    Q_INVOKABLE void moveBreakAt(const QString &line, const QString &cycle);

    // Reads the trap from the core
    void refreshBreakAt();

    bool breakAtEnabled() const { return m_breakAtEnabled; }
    QString breakAtLine() const { return formatNumber(m_breakAtLine, 3); }
    QString breakAtCycle() const { return formatNumber(m_breakAtCycle, 3); }

    bool isActive() const { return m_active; }
    void setActive(bool value);

    QString beamPosition() const { return m_beamPosition; }

  protected:

    // Time between two refreshes
    virtual utl::Time refreshInterval() const { return utl::Time::milliseconds(250); }

    virtual void refreshData() { };

    // Formats a number in the format the user has selected. If padding is
    // enabled, the number is extended to the given number of digits.
    QString formatNumber(qint64 value, int digits) const;

    // The number format for the disassembler
    tiara::DasmNumbers dasmNumbers() const;

  private:

    // Returns the trap that is shown in the "Break at" controls
    static std::optional<tiara::GuardInfo> beamtrap();

    // Converts the entered position into a beam trap address
    std::optional<u32> parsePosition(const QString &line, const QString &cycle) const;

  signals:

    void activeChanged();
    void beamPositionChanged();
    void breakAtChanged();
};
