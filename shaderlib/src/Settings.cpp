// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Settings.h"
#include "ShaderLibrary.h"

#include <algorithm>
#include <cmath>

namespace shaderlib {

float
Setting::sanitize(float value) const
{
    if (!std::isfinite(value)) return fallback;

    if (!items.empty()) {

        for (auto &item : items) if (float(item.second) == std::round(value)) return std::round(value);
        return fallback;
    }

    // Snap to the steps, which start at the minimum
    if (step > 0.0f) value = min + std::round((value - min) / step) * step;

    return std::clamp(value, min, max);
}

const Setting *
SettingGroup::find(const std::string &key) const
{
    for (auto &setting : settings) if (setting.key == key) return &setting;
    return nullptr;
}

bool
Settings::setShader(const std::string &id)
{
    if (!ShaderLibrary::contains(id)) return false;

    shaderId = id;
    return true;
}

float
Settings::get(const std::string &key) const
{
    if (auto it = values.find(key); it != values.end()) return it->second;

    auto *setting = ShaderLibrary::findSetting(key);
    return setting ? setting->fallback : 0.0f;
}

int
Settings::getInt(const std::string &key) const
{
    return int(std::lround(get(key)));
}

bool
Settings::set(const std::string &key, float value)
{
    auto *setting = ShaderLibrary::findSetting(key);
    if (!setting) return false;

    value = setting->sanitize(value);
    if (value == setting->sanitize(setting->fallback)) {
        values.erase(key);
    } else {
        values[key] = value;
    }
    return true;
}

bool
Settings::active() const
{
    return shaderId != "none"
        || getInt("RESAMPLE.X") != 1
        || getInt("RESAMPLE.Y") != 1
        || getInt("DEBUG.AREA") != 0;
}

}
