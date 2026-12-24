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

#include <QString>
#include <QStringList>

#include <algorithm>
#include <cmath>
#include <stdexcept>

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

void
Settings::resetShader()
{
    auto *entry = ShaderLibrary::find(shaderId);
    if (!entry) return;

    for (auto &group : entry->groups) for (auto &setting : group.settings) reset(setting.key);
}

std::string
Settings::toString(float value)
{
    return QString::number(double(value), 'g', 6).toStdString();
}

bool
Settings::parse(const std::string &str, float &value)
{
    // QString doesn't depend on the locale, in contrast to std::stof
    bool ok = false;
    const float result = QString::fromStdString(str).toFloat(&ok);
    if (!ok || !std::isfinite(result)) return false;

    value = result;
    return true;
}

std::map<std::string, std::string>
Settings::pairs() const
{
    std::map<std::string, std::string> result;

    if (shaderId != Settings().shaderId) result["SHADER"] = shaderId;
    for (auto &[key, value] : values) result[key] = toString(value);

    return result;
}

Settings
Settings::fromPairs(const std::map<std::string, std::string> &pairs)
{
    Settings result;

    for (auto &[key, str] : pairs) {

        float value;
        if (key == "SHADER") {
            result.setShader(str);
        } else if (parse(str, value)) {
            result.set(key, value);
        }
    }
    return result;
}

std::string
Settings::text() const
{
    std::string result = "# Shader settings\n\nSHADER=" + shaderId + "\n";

    auto add = [&](const SettingGroup &group) {

        result += "\n[" + group.title + "]\n";
        for (auto &setting : group.settings) {
            result += setting.key + "=" + toString(get(setting.key)) + "\n";
        }
    };

    if (auto *entry = ShaderLibrary::find(shaderId)) for (auto &group : entry->groups) add(group);
    add(ShaderLibrary::resamplerSettings());

    return result;
}

Settings
Settings::fromText(const std::string &text)
{
    std::map<std::string, std::string> pairs;

    for (auto line : QString::fromStdString(text).split('\n')) {

        // Remove comments. The section names only serve as an orientation for the user.
        line = line.section('#', 0, 0).trimmed();

        const auto pos = line.indexOf('=');
        if (pos > 0) pairs[line.left(pos).trimmed().toUpper().toStdString()] = line.mid(pos + 1).trimmed().toStdString();
    }

    const auto it = pairs.find("SHADER");
    if (it == pairs.end()) throw std::runtime_error("This file does not contain any shader settings.");
    if (!ShaderLibrary::contains(it->second)) throw std::runtime_error("Unknown shader: " + it->second);

    return fromPairs(pairs);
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
