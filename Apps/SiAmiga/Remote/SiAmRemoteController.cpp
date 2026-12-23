// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "SiAmRemoteController.h"
#include "SiAmController.h"

#include <algorithm>
#include <utility>

using namespace vamiga;

SiAmRemoteController::SiAmRemoteController(SiAmController *parent)
    : Controller(parent), parent(parent)
{
    m_releaseTimer.setSingleShot(true);
    m_moveTimer.setInterval(20);
    m_moveTimer.setTimerType(Qt::PreciseTimer);

    connect(&m_releaseTimer, &QTimer::timeout, this, &SiAmRemoteController::releaseNow);
    connect(&m_moveTimer, &QTimer::timeout, this, &SiAmRemoteController::moveMouse);
}

void
SiAmRemoteController::setMouseMode(bool value)
{
    if (m_mouseMode != value) {

        releaseNow();
        m_mouseMode = value;
        emit mouseModeChanged();
    }
}

void
SiAmRemoteController::press(int button)
{
    releaseNow();

    if (!parent->isRunning()) return;
    m_pressTime.start();

    if (button >= Up) {

        m_mouseMode ? pressMouse(Pad(button)) : pressJoystick(Pad(button));

    } else {

        parent->getKeyboardController()->press(button);
        m_releaseAction = [this, button] { parent->getKeyboardController()->release(button); };
    }
}

void
SiAmRemoteController::release()
{
    if (!m_releaseAction) return;

    const auto elapsed = m_pressTime.elapsed();
    elapsed < minimumTime ? m_releaseTimer.start(minimumTime - int(elapsed)) : releaseNow();
}

void
SiAmRemoteController::releaseNow()
{
    m_releaseTimer.stop();

    if (auto action = std::exchange(m_releaseAction, nullptr)) action();
}

void
SiAmRemoteController::tapMediaKey(int key)
{
    if (parent->isRunning()) SiAmController::core().keyboard.press(KeyCode(key), 0.0, 0.1);
}

void
SiAmRemoteController::pressJoystick(Pad button)
{
    auto trigger = [this](GamePadAction pressed, GamePadAction released) {

        SiAmController::core().controlPort2.joystick.trigger(pressed);
        m_releaseAction = [released] { SiAmController::core().controlPort2.joystick.trigger(released); };
    };

    switch (button) {

        case Up:    trigger(GamePadAction::PULL_UP,     GamePadAction::RELEASE_Y); break;
        case Down:  trigger(GamePadAction::PULL_DOWN,   GamePadAction::RELEASE_Y); break;
        case Left:  trigger(GamePadAction::PULL_LEFT,   GamePadAction::RELEASE_X); break;
        case Right: trigger(GamePadAction::PULL_RIGHT,  GamePadAction::RELEASE_X); break;
        case A:     trigger(GamePadAction::PRESS_FIRE,  GamePadAction::RELEASE_FIRE); break;
        case B:     trigger(GamePadAction::PRESS_FIRE2, GamePadAction::RELEASE_FIRE2); break;
    }
}

void
SiAmRemoteController::pressMouse(Pad button)
{
    auto trigger = [this](GamePadAction pressed, GamePadAction released) {

        SiAmController::core().controlPort1.mouse.trigger(pressed);
        m_releaseAction = [released] { SiAmController::core().controlPort1.mouse.trigger(released); };
    };

    switch (button) {

        case Up:    startMoving({ 0, -1 }); break;
        case Down:  startMoving({ 0, 1 }); break;
        case Left:  startMoving({ -1, 0 }); break;
        case Right: startMoving({ 1, 0 }); break;
        case A:     trigger(GamePadAction::PRESS_LEFT,  GamePadAction::RELEASE_LEFT); break;
        case B:     trigger(GamePadAction::PRESS_RIGHT, GamePadAction::RELEASE_RIGHT); break;
    }
}

void
SiAmRemoteController::startMoving(QPointF direction)
{
    m_direction = direction;
    m_speed = 2.0;
    m_releaseAction = [this] { m_moveTimer.stop(); };

    moveMouse();
    m_moveTimer.start();
}

void
SiAmRemoteController::moveMouse()
{
    if (!parent->isRunning()) return;

    // The speed increases as long as the button is held down
    SiAmController::core().controlPort1.mouse.setDxDy(m_speed * m_direction.x(), m_speed * m_direction.y());
    m_speed = std::min(m_speed + 0.2, 8.0);
}
