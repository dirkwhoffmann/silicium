// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace shaderlib {

class Settings;

/* Describes a single value that can be configured. The settings panel of an
 * application is built from these descriptions.
 */
struct Setting {

    // Unique name, consisting of a prefix and an identifier (e.g. RESAMPLE.X)
    std::string key;

    // Title in the settings panel
    std::string title;

    // Value range and step size. For menus, the range is derived from the items.
    float min = 0.0f;
    float max = 1.0f;
    float step = 0.01f;

    // The value if nothing else is configured
    float fallback = 0.0f;

    // Menu items and their values. Empty for numeric settings.
    std::vector<std::pair<std::string, int>> items {};

    // Checks whether the setting has an effect, given all others (optional)
    std::function<bool(const Settings &)> available {};

    // Translates a value into the text shown in the settings panel (optional)
    std::function<std::string(float)> format {};

    // Limits a value to the range, a multiple of the step size, or a menu item
    float sanitize(float value) const;
};

// Settings that belong together
struct SettingGroup {

    std::string title;

    // Key of the setting that switches the group on or off (may be empty)
    std::string enableKey;

    std::vector<Setting> settings;

    const Setting *find(const std::string &key) const;
};

using SettingGroups = std::vector<SettingGroup>;

/* The current configuration. Only values that differ from their fallback are
 * stored. A copy can be handed over to the render thread.
 */
class Settings {

    // Identifier of the selected shader (see ShaderLibrary)
    std::string shaderId = "none";

    // All values that differ from their fallback
    std::map<std::string, float> values;

  public:

    const std::string &shader() const { return shaderId; }

    // Selects a shader. Returns false if there is no such shader.
    bool setShader(const std::string &id);

    // Returns a value. An unknown key is a programming error and yields 0.
    float get(const std::string &key) const;
    int getInt(const std::string &key) const;
    bool getBool(const std::string &key) const { return get(key) != 0.0f; }

    // Changes a value. Returns false and does nothing if the key is unknown.
    bool set(const std::string &key, float value);

    // Goes back to the fallback values
    void reset(const std::string &key) { values.erase(key); }
    void reset() { *this = Settings(); }

    // Restores the defaults of the selected shader
    void resetShader();

    // Provides all values that differ from their fallback
    const std::map<std::string, float> &modified() const { return values; }

    /* Converts the settings to name-value pairs and back. This is the format
     * the emulator cores store. The selected shader has the name SHADER. Unknown
     * names, unknown shaders, and malformed values are ignored.
     */
    std::map<std::string, std::string> pairs() const;
    static Settings fromPairs(const std::map<std::string, std::string> &pairs);

    /* Converts the settings to the contents of a settings file and back. A file
     * contains all settings that make up the look of the picture, including
     * those with a default value. The texture debugger is left out. Parsing
     * throws an exception if the text doesn't select a known shader.
     */
    std::string text() const;
    static Settings fromText(const std::string &text);

    // Converts a value to a string and back, regardless of the user's locale
    static std::string toString(float value);
    static bool parse(const std::string &str, float &value);

    // Checks whether the settings have any effect on the picture
    bool active() const;

    bool operator==(const Settings &other) const = default;
};

}
