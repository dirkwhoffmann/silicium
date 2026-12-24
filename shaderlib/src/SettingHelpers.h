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

namespace shaderlib {

// Shortcuts for describing the settings of a shader

using Items = std::vector<std::pair<std::string, int>>;
using Condition = std::function<bool(const Settings &)>;

inline Setting
slider(const char *key, const char *title, float min, float max, float step, float fallback,
       Condition available = {})
{
    return { .key = key, .title = title, .min = min, .max = max, .step = step, .fallback = fallback,
             .available = std::move(available) };
}

inline Setting
menu(const char *key, const char *title, float fallback, Items items)
{
    return { .key = key, .title = title, .fallback = fallback, .items = std::move(items) };
}

inline Setting
toggle(const char *key, const char *title, float fallback)
{
    return menu(key, title, fallback, { { "Off", 0 }, { "On", 1 } });
}

}
