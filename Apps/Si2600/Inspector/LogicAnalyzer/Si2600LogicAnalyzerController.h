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
#include "Tiara.h"
#include <QVariantList>

/* Controller of the logic analyzer, which manages the four probes. The state
 * of the probes is held by the core (LA_PROBEx and LA_ADDRx). The analyzer
 * records while the panel is open (LA_CONNECT).
 */
class Si2600LogicAnalyzerController : public Si2600InspectorController {

    Q_OBJECT

    // An entry of the probe menu. Separators have no name
    struct Preset { const char *name; tiara::Probe probe; int addr = -1; };
    static const std::vector<Preset> presets;

  public:

    explicit Si2600LogicAnalyzerController(Si2600Controller *parent = nullptr);

    // The entries of the probe menu: { name, separator, hasAddress }
    Q_INVOKABLE QVariantList presetModel() const;

    // Connects a channel to the signal of a menu entry
    Q_INVOKABLE void selectPreset(int channel, int index);

    // Returns the menu entry that matches the state of a channel
    Q_INVOKABLE int presetIndex(int channel) const;

    // Returns the probed address as a hexadecimal number. The result is empty
    // if the channel is not connected to memory
    Q_INVOKABLE QString probeAddress(int channel) const;

    // Connects a channel to a memory address
    Q_INVOKABLE void selectAddress(int channel, const QString &hex);

  signals:

    // Asks the view to read the trace
    void traceChanged();

  protected:

    utl::Time refreshInterval() const override { return utl::Time::milliseconds(100); }
    void refreshData() override { emit traceChanged(); }

  private:

    static tiara::Probe probe(int channel);
    static int address(int channel);
    static void connectProbe(int channel, tiara::Probe probe, int addr);
};
