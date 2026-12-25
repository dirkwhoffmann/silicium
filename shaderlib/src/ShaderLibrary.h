// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "Settings.h"
#include "Shader.h"
#include <functional>
#include <memory>

namespace shaderlib {

// The list of all available shaders
class ShaderLibrary {

  public:

    struct Entry {

        // Identifier used in configuration files
        std::string id;

        // Name in the settings panel
        std::string name;

        // Brief description in the settings panel
        std::string description;

        // The settings of this shader
        SettingGroups groups;

        // Creates an instance
        std::function<std::unique_ptr<Shader>()> create;
    };

    // The first entry leaves the picture as it is
    static const std::vector<Entry> &shaders();

    static const Entry *find(const std::string &id);
    static bool contains(const std::string &id) { return find(id) != nullptr; }

    // Describes the settings of the resampler (RESAMPLE.*)
    static const SettingGroup &resamplerSettings();

    // Looks up a setting of a shader, the resampler, or the debugger
    static const Setting *findSetting(const std::string &key);
};

}
