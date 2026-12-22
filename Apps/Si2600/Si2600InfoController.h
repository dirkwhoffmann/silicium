// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "Controller.h"
#include "Tiara.h"
#include "utl/chrono/Time.h"
#include <QUrl>

/* Shared proxy to the state of the core.
 *
 * refresh() is called if the core has reported a change. Values that change all
 * the time are sampled on demand: requestUpdate() renews the copy of the CPU
 * and the beam position if it is older than the given number of seconds. Like
 * this, several open inspectors don't interrupt the emulator more often than a
 * single one.
 */

class Si2600Controller;

class Si2600InfoController : public Controller {

    Q_OBJECT

    Si2600Controller *parent = nullptr;

    tiara::EmulatorInfo m_emuInfo { };
    tiara::AtariInfo m_atariInfo { };
    tiara::CPUInfo m_cpuInfo { };
    tiara::TIARevision m_revision { };
    bool m_switches[5] = { };
    bool m_mute = false;
    tiara::RemoteManagerInfo m_srvInfo { };

    // Time of the latest update
    utl::Time m_lastUpdate = 0;

  public:

    explicit Si2600InfoController(Si2600Controller *parent = nullptr);

    void requestUpdate(double interval);
    void refresh();

    // Called if the core reports that the sound has been switched off or on
    void setMute(bool value);

    const tiara::AtariInfo &atariInfo() const { return m_atariInfo; }
    const tiara::CPUInfo &cpuInfo() const { return m_cpuInfo; }


    //
    // CPU
    //

    Q_PROPERTY(int pc READ pc NOTIFY infoChanged)
    Q_PROPERTY(int sp READ sp NOTIFY infoChanged)
    Q_PROPERTY(int a READ a NOTIFY infoChanged)
    Q_PROPERTY(int x READ x NOTIFY infoChanged)
    Q_PROPERTY(int y READ y NOTIFY infoChanged)

    Q_PROPERTY(bool flagN READ flagN NOTIFY infoChanged)
    Q_PROPERTY(bool flagV READ flagV NOTIFY infoChanged)
    Q_PROPERTY(bool flagB READ flagB NOTIFY infoChanged)
    Q_PROPERTY(bool flagD READ flagD NOTIFY infoChanged)
    Q_PROPERTY(bool flagI READ flagI NOTIFY infoChanged)
    Q_PROPERTY(bool flagZ READ flagZ NOTIFY infoChanged)
    Q_PROPERTY(bool flagC READ flagC NOTIFY infoChanged)

    Q_PROPERTY(bool irqLine READ irqLine NOTIFY infoChanged)
    Q_PROPERTY(bool nmiLine READ nmiLine NOTIFY infoChanged)
    Q_PROPERTY(bool rdyLine READ rdyLine NOTIFY infoChanged)
    Q_PROPERTY(bool jammed READ jammed NOTIFY infoChanged)

    int pc() const { return m_cpuInfo.pc0; }
    int sp() const { return m_cpuInfo.sp; }
    int a() const { return m_cpuInfo.a; }
    int x() const { return m_cpuInfo.x; }
    int y() const { return m_cpuInfo.y; }
    bool flagN() const { return m_cpuInfo.sr & 0x80; }
    bool flagV() const { return m_cpuInfo.sr & 0x40; }
    bool flagB() const { return m_cpuInfo.sr & 0x10; }
    bool flagD() const { return m_cpuInfo.sr & 0x08; }
    bool flagI() const { return m_cpuInfo.sr & 0x04; }
    bool flagZ() const { return m_cpuInfo.sr & 0x02; }
    bool flagC() const { return m_cpuInfo.sr & 0x01; }
    bool irqLine() const { return m_cpuInfo.irq; }
    bool nmiLine() const { return m_cpuInfo.nmi; }
    bool rdyLine() const { return m_cpuInfo.rdy; }
    bool jammed() const { return m_cpuInfo.jammed; }


    //
    // Emulator
    //

    Q_PROPERTY(bool warping READ warping NOTIFY infoChanged)
    Q_PROPERTY(bool tracking READ tracking NOTIFY infoChanged)
    Q_PROPERTY(bool mute READ mute NOTIFY infoChanged)
    Q_PROPERTY(QString videoStandard READ videoStandard NOTIFY infoChanged)

    bool warping() const { return m_emuInfo.warping; }
    bool tracking() const { return m_emuInfo.tracking; }
    bool mute() const { return m_mute; }
    QString videoStandard() const { return QString::fromUtf8(tiara::TIARevisionEnum::key(m_revision)); }


    //
    // Remote servers
    //

    // State of the worst-off server (SrvState), which colors the statusbar icon
    Q_PROPERTY(int serverState READ serverState NOTIFY infoChanged)

    // State of the individual servers (SrvState)
    Q_PROPERTY(int rshServerState READ rshServerState NOTIFY infoChanged)
    Q_PROPERTY(int rpcServerState READ rpcServerState NOTIFY infoChanged)
    Q_PROPERTY(int promServerState READ promServerState NOTIFY infoChanged)
    Q_PROPERTY(int mcpServerState READ mcpServerState NOTIFY infoChanged)

    int serverState() const;
    int rshServerState() const { return int(m_srvInfo.rshInfo.state); }
    int rpcServerState() const { return int(m_srvInfo.rpcInfo.state); }
    int promServerState() const { return int(m_srvInfo.promInfo.state); }
    int mcpServerState() const { return int(m_srvInfo.mcpInfo.state); }

    // How a server state reads in the UI (LED, Phosphor icon, name)
    Q_INVOKABLE QUrl serverStateLed(int state) const;
    Q_INVOKABLE QString serverStateIcon(int state) const;
    Q_INVOKABLE QString serverStateName(int state) const;


    //
    // Front panel
    //

    Q_PROPERTY(bool blackWhite READ blackWhite NOTIFY infoChanged)
    Q_PROPERTY(bool easyA READ easyA NOTIFY infoChanged)
    Q_PROPERTY(bool easyB READ easyB NOTIFY infoChanged)

    bool blackWhite() const { return m_switches[long(tiara::PanelSwitch::COLOR)]; }
    bool easyA() const { return m_switches[long(tiara::PanelSwitch::DIFF_A)]; }
    bool easyB() const { return m_switches[long(tiara::PanelSwitch::DIFF_B)]; }

  signals:

    void infoChanged();
};
