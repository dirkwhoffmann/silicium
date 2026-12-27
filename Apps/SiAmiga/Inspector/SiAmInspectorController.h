// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "VAmiga.h"
#include "Controller.h"
#include "utl/common.h"
#include "utl/chrono/Time.h"
#include <optional>

// Skeleton counterpart to SiC64InspectorController. SiC64's version is the
// shared base for a whole family of derived, per-panel controllers
// (SiC64EventController, SiC64CIAController, ...), each sampling its own
// slice of the core and each getting its own inspector window. SiAmiga
// doesn't have that per-panel data plumbing yet -- SiAmInspectorWindow.qml
// hosts every panel (CPU, Bus, CIA, Memory, Agnus, Copper, Blitter, Paula,
// Denise, Port, Events) as stub content behind one sidebar instead of one
// window per panel -- so for now there is exactly one instance of this
// class, owned by SiAmController and shared by every panel, rather than one
// per panel. It carries the things every future panel controller will need
// regardless of what it samples: the "is any inspector panel currently
// visible" flag driving a throttled tick(), the hex/decimal number-format
// toggle the shared toolbar exposes, and (now that SiAmInfoController
// exists) the frame:vpos:hpos beam-position readout the toolbar shows --
// mirrors SiC64InspectorController::refresh() sampling C64Info through
// SiC64InfoController the same way. Panel-specific data controllers (an
// eventual SiAmCPUController, SiAmAgnusController, ...) are expected to
// derive from this the way SiC64's do from SiC64InspectorController, once a
// given panel grows real content.
class SiAmInspectorController : public Controller {

    Q_OBJECT

  public:

    /* The source all inspector panels use to request track mode from the
     * core. Sources 0 to 6 are available to the clients of the API.
     */
    static constexpr long trackSource = 0;

  protected:

    class SiAmController *parent = nullptr;

    bool m_active = false;

    /* Number of inspector panels on screen. Like vAmiga, the emulator records
     * snapshots of all components (auto inspection) as long as one is open.
     */
    static inline int numActive = 0;

    // Number format shown by every panel, toggled from SiAmInspectorToolbar's
    // format menu. Unlike SiC64 (which routes this through a shared
    // C64Actions object), SiAmiga's toolbars call controllers directly (see
    // SiAmToolbar.qml), so these live here as plain properties instead.
    bool m_hex = true;
    bool m_padded = false;

    // frame:vpos:hpos readout, formatted per formatNumber() below. Shown in
    // the shared toolbar (SiAmInspectorToolbar) regardless of which panel
    // is on screen -- see SiC64InspectorController's own m_beamPosition for
    // why this lives on the shared base rather than a specific panel.
    QString m_beamPosition;

    // The beam trap shown in the "Break at" controls of the toolbar
    bool m_breakAtEnabled = false;
    int m_breakAtLine = 100;
    int m_breakAtCycle = 0;

    // Wall-clock time of the last refresh, used to throttle tick() to ~4 Hz
    utl::Time lastRefresh = 0;

  public:

    explicit SiAmInspectorController(SiAmController *parent = nullptr);

    // Called by SiAmController::tick(). No-op
    // unless active; otherwise refreshes at most once per refreshInterval().
    void tick();

    // The shortest time between two refreshes, in seconds
    virtual qreal refreshInterval() const { return 0.25; }

    // Refreshes shared state, then the derived controller's own data
    // (refreshData()). Public so a future format-change action can force an
    // immediate reformat, mirroring SiC64InspectorController::refresh().
    void refresh();

    Q_PROPERTY(bool active READ isActive WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(bool hex READ isHex WRITE setHex NOTIFY formatChanged)
    Q_PROPERTY(bool padded READ isPadded WRITE setPadded NOTIFY formatChanged)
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

    bool isHex() const { return m_hex; }
    void setHex(bool value);

    bool isPadded() const { return m_padded; }
    void setPadded(bool value);

    QString beamPosition() const { return m_beamPosition; }

  protected:

    // Samples the derived controller's own info and emits its change
    // signal. Called by refresh() after any shared state has been updated.
    // No-op here -- there is no shared data source yet to sample (see the
    // class comment).
    virtual void refreshData() { }

    // Formats a value per the hex/padded properties above. 'digits' is the
    // field's natural width (e.g. 2 for a byte, 4 for a word), used as the
    // zero-padding width when padding is on and ignored (unpadded)
    // otherwise. Mirrors SiC64InspectorController::formatNumber(), shared
    // here so every future derived controller's refreshData() formats
    // numbers the same way.
    QString formatNumber(qint64 value, int digits) const;

    // The number format for the disassemblers
    vamiga::DasmNumbers dasmNumbers() const;

  private:

    // Converts the entered position into a beam trap address
    std::optional<u32> parsePosition(const QString &line, const QString &cycle) const;

  signals:

    void activeChanged();
    void formatChanged();
    void beamPositionChanged();
    void breakAtChanged();
};
