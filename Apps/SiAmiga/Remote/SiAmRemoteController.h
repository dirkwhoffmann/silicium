// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "Controller.h"
#include "VAmiga.h"
#include <QElapsedTimer>
#include <QPointF>
#include <QTimer>
#include <functional>

/* Remote control of the CDTV. Every button has a number. A number below 128 is
 * an Amiga key code, all others are listed in the Pad enumeration.
 *
 * The digits, Enter, and Escape are sent as ordinary keys. The direction pad
 * and the buttons A and B act as a joystick in port 2 or as a mouse in port 1.
 * The assignment of A and B is an assumption.
 */
class SiAmRemoteController : public Controller {

    Q_OBJECT

    class SiAmController *parent = nullptr;

public:

    // Numbers of the direction pad and the two buttons
    enum Pad { Up = 200, Down, Left, Right, A, B };
    Q_ENUM(Pad)

    // A tap may be shorter than a frame. Buttons are held down for this time at least.
    static constexpr int minimumTime = 60;

private:

    // Indicates if the direction pad acts as a mouse
    bool m_mouseMode = false;

    // The function to call when the pressed button is released
    std::function<void()> m_releaseAction;

    // Measures how long the button has been pressed
    QElapsedTimer m_pressTime;

    // Delays the release of a button that has been tapped
    QTimer m_releaseTimer;

    // Moves the mouse as long as a direction is held down
    QTimer m_moveTimer;
    QPointF m_direction;
    double m_speed = 0.0;


    //
    // Methods
    //

public:

    explicit SiAmRemoteController(SiAmController *parent = nullptr);

    Q_PROPERTY(bool mouseMode READ mouseMode WRITE setMouseMode NOTIFY mouseModeChanged)
    bool mouseMode() const { return m_mouseMode; }
    void setMouseMode(bool value);

    // Presses a button. There is a single mouse pointer. Hence, the previous
    // button is released if it is still down.
    Q_INVOKABLE void press(int button);

    // Releases the pressed button, but not before the minimum time is over
    Q_INVOKABLE void release();

    // Releases the pressed button immediately
    Q_INVOKABLE void releaseNow();

    // Presses and releases a media key (see MediaKey)
    Q_INVOKABLE void tapMediaKey(int key);

private:

    void pressJoystick(Pad button);
    void pressMouse(Pad button);
    void startMoving(QPointF direction);
    void moveMouse();


    //
    // Signals
    //

signals:

    void mouseModeChanged();
};
