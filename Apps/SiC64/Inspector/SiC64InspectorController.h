// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "VirtualC64.h"
#include "Controller.h"
#include "utl/common.h"
#include "utl/chrono/Time.h"
#include <optional>

//
// Base class for the inspector sub-controllers (SiC64EventController,
// SiC64CIAController, ...). Hosts everything they share:
//
//   - the "active" flag the owning inspector window sets as it shows/hides,
//   - the ~4 Hz tick() throttle, and
//   - the beam-position readout (frame:vpos:hpos) shown in every inspector's
//     toolbar (SiC64InspectorToolbar).
//
// Because every open inspector window keeps its own controller ticking, the
// toolbar binds to that window's controller and always sees a live beam
// position -- regardless of which panel (Events, CIA, ...) is showing. (A
// single shared readout owned by, say, the Events controller would go stale
// whenever the Events window was closed.)
//
// Derived controllers add their own panel-specific properties and override
// refreshData() to sample them; the base refresh() updates the shared beam
// position first, then calls refreshData().
//

class SiC64Controller;

class SiC64InspectorController : public Controller {

    Q_OBJECT

  public:

    /* The source all inspector panels use to request track mode from the
     * core. Sources 0 to 6 are available to the clients of the API.
     */
    static constexpr long trackSource = 0;

  protected:

    SiC64Controller *parent = nullptr;

    bool m_active = false;

    /* Number of inspector panels on screen. Like vAmiga, the emulator records
     * snapshots of all components (auto inspection) as long as one is open.
     */
    static inline int numActive = 0;

    // frame:vpos:hpos readout, formatted per SiC64Controller::format
    QString m_beamPosition;

    // The beam trap shown in the "Break at" controls of the toolbar
    bool m_breakAtEnabled = false;
    int m_breakAtLine = 100;
    int m_breakAtCycle = 1;

    // Wall-clock time of the last refresh, used to throttle tick()
    utl::Time lastRefresh = 0;

  public:

    explicit SiC64InspectorController(SiC64Controller *parent = nullptr);

    // Called by SiC64Controller::tick(). No-op
    // unless active; otherwise refreshes once per refreshInterval().
    void tick();

    // Updates the shared beam position, then the derived controller's own
    // data (refreshData()). Public so SiC64Controller::setFormat() can force
    // an immediate reformat.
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

    // Samples the derived controller's own info and emits its change signal.
    // Called by refresh() after the shared beam position has been updated.
    virtual void refreshData() { };

    // Formats a value per SiC64Controller's shared format setting (hex/decimal,
    // zero-padded or not -- see SiC64InspectorToolbar's format combo box).
    // 'digits' is the field's natural width (e.g. 2 for a byte, 4 for a
    // word), used as the zero-padding width when padding is on and ignored
    // (unpadded) otherwise. Shared by every derived controller's
    // refreshData() so the format combo box affects every numeric field the
    // same way.
    QString formatNumber(qint64 value, int digits) const;

    // The number format for the disassembler
    vc64::DasmNumbers dasmNumbers() const;

  private:

    // Converts the entered position into a beam trap address
    std::optional<u32> parsePosition(const QString &line, const QString &cycle) const;

  signals:

    void activeChanged();
    void beamPositionChanged();
    void breakAtChanged();
};
