// -----------------------------------------------------------------------------
// This file is part of Tiara
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// This FILE is dual-licensed. You are free to choose between:
//
//     - The GNU General Public License v3 (or any later version)
//     - The Mozilla Public License v2
//
// SPDX-License-Identifier: GPL-3.0-or-later OR MPL-2.0
// -----------------------------------------------------------------------------

#pragma once

#include "RegressionTesterTypes.h"
#include "SubComponent.h"
#include "Constants.h"
#include <filesystem>

namespace tiara {

class RegressionTester final : public SubComponent {

    Descriptions descriptions = {{

        .type           = Class::RegressionTester,
        .name           = "RegressionTester",
        .description    = "Regression Tester",
        .shell          = "regression"
    }};

    Options options = {

        Opt::DBG_WATCHDOG
    };

    // Current configuration
    RegressionTesterConfig config = { };

    // Pixel area written to the test image (the entire visible width)
    static constexpr isize X1 = FIRST_VISIBLE_PIXEL;
    static constexpr isize Y1 = 0;
    static constexpr isize X2 = FIRST_VISIBLE_PIXEL + VISIBLE_PIXELS;
    static constexpr isize Y2 = Tex::height;

    // CPU cycle at which the watchdog fires (0 = disabled)
    Cycle deadline = 0;

public:

    // Path to the default screenshot directory
    std::filesystem::path screenshotPath = "/tmp";

    // Pixel area which is taken from the emulator texture
    isize x1 = X1;
    isize y1 = Y1;
    isize x2 = X2;
    isize y2 = Y2;


    //
    // Methods
    //

public:

    using SubComponent::SubComponent;

    RegressionTester& operator= (const RegressionTester& other) { return *this; }


    //
    // Methods from Serializable
    //

public:

    template <class T> void serialize(T& worker) { } SERIALIZERS(serialize);


    //
    // Methods from CoreComponent
    //

public:

    const Descriptions &getDescriptions() const override { return descriptions; }

private:

    void _dump(Category category, std::ostream &os) const override;


    //
    // Methods from Configurable
    //

public:

    const RegressionTesterConfig &getConfig() const { return config; }
    const Options &getOptions() const override { return options; }
    i64 getOption(Opt opt) const override;
    void checkOption(Opt opt, i64 value) override;
    void setOption(Opt opt, i64 value) override;


    //
    // Running a regression test
    //

public:

    // Reverts to factory settings and applies a test fixture
    void prepare(RegressionScheme scheme);

    // Runs a test case
    void run(const std::filesystem::path &path);

    // Creates the test image and exits the emulator
    void dumpTexture(const std::filesystem::path &path);
    void dumpTexture(std::ostream &os) const;


    //
    // Debug features
    //

public:

    // Starts (value > 0) or stops (value == 0) a watchdog timer
    void setWatchdog(Cycle cycles);

    // Checks the watchdog (called at the end of each frame)
    void endFrame();
};

}
