// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "ShaderLibrary.h"
#include "ColorFilter.h"
#include "ColorSplitter.h"
#include "CrtEasy.h"
#include "Debugger.h"
#include "Resampler.h"
#include "Sankara.h"

#include <cmath>
#include <unordered_map>

namespace shaderlib {

namespace {

// Leaves the picture as it is
class Passthrough : public Shader {

    Resampler resampler;

  public:

    void beginFrame() override { resampler.beginFrame(); }

    bool run(const Context &context, const Settings &, QRhiTexture *input, QRhiTexture *output) override {
        return resampler.run(context, Resampler::Bilinear, input, output);
    }
};

}

const std::vector<ShaderLibrary::Entry> &
ShaderLibrary::shaders()
{
    static const std::vector<Entry> entries {

        { "none", "None", { }, [] { return std::make_unique<Passthrough>(); } },
        { "sankara", "Sankara", Sankara::settings(), [] { return std::make_unique<Sankara>(); } },
        { "crteasy", "CRT Easy", CrtEasy::settings(), [] { return std::make_unique<CrtEasy>(); } },
        { "colorfilter", "Color Filter", ColorFilter::settings(), [] { return std::make_unique<ColorFilter>(); } },
        { "colorsplitter", "Color Splitter", ColorSplitter::settings(), [] { return std::make_unique<ColorSplitter>(); } }
    };
    return entries;
}

const ShaderLibrary::Entry *
ShaderLibrary::find(const std::string &id)
{
    for (auto &entry : shaders()) if (entry.id == id) return &entry;
    return nullptr;
}

const SettingGroup &
ShaderLibrary::resamplerSettings()
{
    auto percentage = [](float value) { return std::to_string(std::lround(100 / value)) + " %"; };

    static const SettingGroup group {

        .title = "Resampler",
        .enableKey = "",
        .settings = {

            {   .key = "RESAMPLE.FILTER", .title = "Filter", .fallback = Resampler::Bilinear,
                .items = { { "Bilinear", Resampler::Bilinear }, { "Lanczos", Resampler::Lanczos } } },

            // The resolution is divided by these values
            {   .key = "RESAMPLE.X", .title = "Scale X", .min = 1, .max = 4, .step = 1, .fallback = 1,
                .format = percentage },
            {   .key = "RESAMPLE.Y", .title = "Scale Y", .min = 1, .max = 4, .step = 1, .fallback = 1,
                .format = percentage }
        }
    };
    return group;
}

const Setting *
ShaderLibrary::findSetting(const std::string &key)
{
    // The settings are looked up in every frame
    static const auto index = [] {

        std::unordered_map<std::string, const Setting *> result;
        auto add = [&](const SettingGroup &group) {
            for (auto &setting : group.settings) result[setting.key] = &setting;
        };

        add(resamplerSettings());
        add(Debugger::settings());
        for (auto &entry : shaders()) for (auto &group : entry.groups) add(group);
        return result;
    }();

    auto it = index.find(key);
    return it == index.end() ? nullptr : it->second;
}

}
