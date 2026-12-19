// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "Gamepad.h"
#include "GamepadManager.h"
#include <QMap>
#include <QObject>

class SDLManagerDelegate {

public:

    virtual void sdlAxisEvent(int id, u64 timestamp, int axis, int value, float normalize) = 0;
    virtual void sdlMotionEvent(int id, u64 timestamp, char state[5]) = 0;
    virtual void sdlButtonEvent(int id, u64 timestamp, int button, bool down) = 0;
};

/* Qt front end of rilib's game pad manager
 *
 * The SDL work is done by retro::input::GamepadManager. This class loads the
 * mapping database from the Qt resources, supplies the user's mappings from
 * the preferences, mirrors the connected devices into Gamepad objects, and
 * turns device changes into a Qt signal.
 */
class SDLManager : public QObject, retro::input::GamepadDelegate {

    friend class InputManager;

    Q_OBJECT

    // The game pad backend
    retro::input::GamepadManager backend;

    // Currently available SDL game pads
    QMap<int, Gamepad> m_gamePads;

    // Delegate
    SDLManagerDelegate *delegate = nullptr;

  signals:

    void countChanged();

  public:

    SDLManager(QObject *parent);
    ~SDLManager();

    void setDelegate(SDLManagerDelegate *ptr) { delegate = ptr; }

    void start();
    void stop();

    // Processes all pending SDL events. Driven by the input manager.
    void poll();

  private:

    // Loads the device database from the assets folder
    void loadDB();

    // Creates the Gamepad object for a device reported by the backend
    static Gamepad makeGamepad(const retro::input::GamepadInfo &info);

    /* Brings all devices in line with the stored preferences: the user's
     * override if there is one, the device's own mapping otherwise. SDL's
     * mapping database is per-process, so every process has to do this for
     * itself -- which is also how a SiC64 instance picks up an edit made in
     * the Hub (see InputManager::updateDevices).
     */
    void applyStoredMappings();

    // Methods from retro::input::GamepadDelegate
    void gamepadAdded(const retro::input::GamepadInfo &pad) override;
    void gamepadRemoved(int id) override;
    void gamepadAxis(int id, uint64_t timestamp, int axis, int value, float normalized) override;
    void gamepadButton(int id, uint64_t timestamp, int button, bool down) override;
};
