// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Logger.h"
#include "SDLManager.h"
#include "Preferences.h"
#include <QFile>
#include <QTextStream>

using retro::input::GamepadManager;
using retro::input::GamepadInfo;

SDLManager::SDLManager(QObject *parent) : QObject(parent)
{
    backend.setDelegate(this);

    // Forward the log messages of the backend
    backend.setLogger([](GamepadManager::LogLevel level, const std::string &msg) {

        auto text = QString::fromStdString(msg);

        switch (level) {

            case GamepadManager::LogLevel::Debug:   qDebug().noquote() << text; break;
            case GamepadManager::LogLevel::Info:    qInfo().noquote() << text; break;
            case GamepadManager::LogLevel::Warning: qWarning().noquote() << text; break;
        }
    });

    // Supply the user's mappings
    backend.setMappingProvider([](const std::string &guid) {

        auto mapping = Preferences::instance().getGamepadMapping(QString::fromStdString(guid));
        return mapping.toStdString();
    });
}

SDLManager::~SDLManager()
{
    stop();
}

void
SDLManager::start()
{
    if (!backend.isRunning()) {

        LogTask task("Starting SDLManager...");

        if (!backend.start()) return;

        // Load device database
        loadDB();
    }
}

void
SDLManager::stop()
{
    if (backend.isRunning()) {

        LogTask task("Stopping SDLManager...");

        backend.stop();
        m_gamePads.clear();
    }
}

void
SDLManager::loadDB()
{
    LogTask task("Loading game controller database...");

    QFile file(":/gamecontrollerdb.txt");

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Could not open mappings file!";
        return;
    }

    auto count = backend.addMappings(QTextStream(&file).readAll().toStdString());

    qCDebug(siLog) << "Read" << count << "game controller mappings.";
}

void
SDLManager::poll()
{
    backend.poll();
}

Gamepad
SDLManager::makeGamepad(const GamepadInfo &info)
{
    Gamepad pad;

    pad.name           = "Gamepad";
    pad.sdlName        = QString::fromStdString(info.name);
    pad.type           = GamepadType::Joystick;
    pad.sdlid          = info.id;
    pad.vendorId       = info.vendorId;
    pad.productId      = info.productId;
    pad.productVersion = info.productVersion;
    pad.guidString     = QString::fromStdString(info.guid);
    pad.mapping        = QString::fromStdString(info.mapping);
    pad.defaultMapping = QString::fromStdString(info.defaultMapping);

    return pad;
}

void
SDLManager::applyStoredMappings()
{
    backend.applyStoredMappings();

    // Keep the copies in sync with the mappings in effect
    for (auto it = m_gamePads.begin(); it != m_gamePads.end(); ++it) {

        if (auto *info = backend.getGamepad(it.key())) {
            it.value().mapping = QString::fromStdString(info->mapping);
        }
    }
}

void
SDLManager::gamepadAdded(const GamepadInfo &info)
{
    m_gamePads.insert(info.id, makeGamepad(info));
    emit countChanged();
}

void
SDLManager::gamepadRemoved(int id)
{
    m_gamePads.remove(id);
    emit countChanged();
}

void
SDLManager::gamepadAxis(int id, uint64_t timestamp, int axis, int value, float normalized)
{
    if (delegate) delegate->sdlAxisEvent(id, timestamp, axis, value, normalized);
}

void
SDLManager::gamepadButton(int id, uint64_t timestamp, int button, bool down)
{
    if (delegate) delegate->sdlButtonEvent(id, timestamp, button, down);
}
