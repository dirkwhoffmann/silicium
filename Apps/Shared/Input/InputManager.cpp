// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "InputManager.h"
#include "AppController.h"
#include "Assets.h"
#include "Logger.h"
#include <QCursor>
#include <algorithm>
#include <utility>
#include <QDateTime>
#include <QGuiApplication>
#include <QQuickWindow>
#include <QTimer>
#include <SDL3/SDL.h>

#ifdef __APPLE__
#include <CoreGraphics/CoreGraphics.h>
#endif

u32
InputManager::physicalKeyCode(QKeyEvent *event)
{
    if constexpr (OS_MACOS) {
        return event->nativeVirtualKey();
    } else {
        return event->nativeScanCode();
    }
}

bool
InputManager::leftShift(QKeyEvent *event)
{
    if constexpr (OS_MACOS)   return event->nativeVirtualKey() == 56;
    if constexpr (OS_WINDOWS) return event->nativeVirtualKey() == 0xA0;
    if constexpr (OS_LINUX)   return event->nativeVirtualKey() == 0xFFE1;

    return false;
}

bool
InputManager::rightShift(QKeyEvent *event)
{
    if constexpr (OS_MACOS)   return event->nativeVirtualKey() == 60;
    if constexpr (OS_WINDOWS) return event->nativeVirtualKey() == 0xA1;
    if constexpr (OS_LINUX)   return event->nativeVirtualKey() == 0xFFE2;

    return false;
}

bool
InputManager::leftMeta(QKeyEvent *event)
{
    if constexpr (OS_MACOS)   return event->nativeVirtualKey() == 59;
    if constexpr (OS_WINDOWS) return event->nativeVirtualKey() == 0xA2;
    if constexpr (OS_LINUX)   return event->nativeVirtualKey() == 0xFFE3;

    return false;
}

bool
InputManager::rightMeta(QKeyEvent *event)
{
    return false;
}

bool
InputManager::leftAlt(QKeyEvent *event)
{
    if constexpr (OS_MACOS)   return event->nativeVirtualKey() == 58;
    if constexpr (OS_WINDOWS) return event->nativeVirtualKey() == 0xA4;
    if constexpr (OS_LINUX)   return event->nativeVirtualKey() == 0xFFE9;

    return false;
}

bool
InputManager::rightAlt(QKeyEvent *event)
{
    if constexpr (OS_MACOS)   return event->nativeVirtualKey() == 61;
    if constexpr (OS_WINDOWS) return event->nativeVirtualKey() == 0xA5;
    if constexpr (OS_LINUX)   return event->nativeVirtualKey() == 0xFFEA;

    return false;
}

bool
InputManager::leftCtrl(QKeyEvent *event)
{
    if constexpr (OS_MACOS)   return event->nativeVirtualKey() == 55;
    if constexpr (OS_WINDOWS) return event->nativeVirtualKey() == 0x5B;
    if constexpr (OS_LINUX)   return event->nativeVirtualKey() == 0xFFEB;

    return false;
}

bool
InputManager::rightCtrl(QKeyEvent *event)
{
    if constexpr (OS_MACOS)   return event->nativeVirtualKey() == 54;
    if constexpr (OS_WINDOWS) return event->nativeVirtualKey() == 0x5C;
    if constexpr (OS_LINUX)   return event->nativeVirtualKey() == 0xFFEC;

    return false;
}

InputManager::InputManager() : QObject()
{
    m_mouseRestTimer.setSingleShot(true);
    m_mouseRestTimer.setInterval(100);
    connect(&m_mouseRestTimer, &QTimer::timeout, this, [this] {

        for (auto &s : m_portState) s.dx = s.dy = 0;
        emit mouseStateChanged();
    });

    m_pollTimer.setTimerType(Qt::PreciseTimer);
    m_pollTimer.setInterval(25);
    connect(&m_pollTimer, &QTimer::timeout, this, [this]() {

        pollGamepads();
        pollMouse();
    });
}

void
InputManager::start()
{
    if (!m_running) {

        LogTask subtask("Starting InputManager...");

        // Install event filter
        QGuiApplication::instance()->installEventFilter(this);

        /* Hand the mouse back when the app is sent to the background.
         *
         * Capturing the mouse is an arrangement with the window system, and
         * the window system ends it on its own when the app deactivates: on
         * macOS the CGDisplayHideCursor() hide count only takes effect while
         * the app is frontmost, so Cmd+Tab puts the pointer back on screen
         * no matter what we think. Without this, m_captureMouse stays true
         * behind the app's back: the pointer is visible and owned by whatever
         * the user switched to, while the event filter still warps it to the
         * window center and swallows the clicks meant for that other app.
         *
         * Releasing here also rebalances the hide count (setCaptureMouse()
         * calls CGDisplayShowCursor()), so the cursor does not vanish again
         * the moment the user comes back.
         */
        connect(qGuiApp, &QGuiApplication::applicationStateChanged,
                this, [this](Qt::ApplicationState state) {

            if (state != Qt::ApplicationActive) setCaptureMouse(false);
        });

        // Initial population
        updateDevices();

        // Rebuild the device list when SDL reports a device change
        connect(&m_sdl, &SDLManager::countChanged, this, &InputManager::updateDevices);

        // Rebuild the device list when the device preferences change
        connect(&preferences(), &Preferences::devicesPrefsChanged, this, &InputManager::updateDevices);

        // Register as delegate
        m_sdl.setDelegate(this);
        m_sdl.start();

        // Start in auto mode
        m_pollTimer.start();

        m_running = true;
    }
}

void
InputManager::stop()
{
    if (m_running) {

        LogTask task("Stopping InputManager...");

        // Gives the cursor back (see setCaptureMouse())
        setCaptureMouse(false);

        m_pollTimer.stop();
        m_sdl.stop();

        m_running = false;
    }
}

void
InputManager::setDelegate(InputManagerDelegate *ptr)
{
    m_delegate = ptr;
}

void
InputManager::removeDelegate(InputManagerDelegate *ptr)
{
    if (m_delegate == ptr) m_delegate = nullptr;
}

void
InputManager::setCaptureWindow(QQuickWindow *window)
{
    m_captureWindow = window;
}

QVariantList
InputManager::deviceList() const
{
    QVariantList list;

    auto icon = [](GamepadType type) {
        switch (type) {
            case GamepadType::None:
                return "block";
            case GamepadType::Mouse:
                return "mouse";
            case GamepadType::Joystick:
                return "joystick";
            case GamepadType::Paddle:
                return "handheld_controller";
            default:
                return "stadia_controller";
        }
    };

    for (const auto &pad : m_devices) {

        QVariantMap map;
        map["name"] = pad.name;
        map["type"] = int(pad.type);
        map["icon"] = icon(pad.type);
        list.append(map);
    }
    return list;
}

Gamepad *
InputManager::getDevice(int index)
{
    if (index >= 0 && index < m_devices.size()) {
        return &m_devices[index];
    }
    return nullptr;
}

Gamepad *
InputManager::getSdlDevice(int sdlid)
{
    // SDL assigns a new ID whenever a device is connected
    for (auto &device : m_devices) {
        if (device.sdlid != -1 && device.sdlid == sdlid) return &device;
    }
    return nullptr;
}

void
InputManager::setPort0(int index)
{
    if (m_port0 != index) {

        // Avoid double-mappings
        if (index != 0 && m_port1 == index) {
            printf("Double mapping detected on port 0\n");
            setPort1(0);
        }

        m_port0 = index;
        emit port0Changed();
        emit port0InfoChanged();
    }
}

void
InputManager::setPort1(int index)
{
    if (m_port1 != index) {

        // Avoid double-mappings
        if (index != 0 && m_port0 == index) {
            printf("Double mapping detected on port 0\n");
            setPort0(0);

        }

        m_port1 = index;
        emit port1Changed();
        emit port1InfoChanged();
    }
}

QVariantList
InputManager::getMouseState() const
{
    QVariantList list;

    for (const auto &s : m_portState) {

        list.append(QVariantMap {
            { "x", s.x }, { "y", s.y }, { "dx", s.dx }, { "dy", s.dy },
            { "left", s.mb[0] }, { "middle", s.mb[1] }, { "right", s.mb[2] }
        });
    }
    return list;
}

QVariantList
InputManager::getJoystickState() const
{
    QVariantList list;

    for (const auto &s : m_portState) {

        list.append(QVariantMap {
            { "up", s.joy[0] }, { "down", s.joy[1] },
            { "left", s.joy[2] }, { "right", s.joy[3] }, { "fire", s.joy[4] }
        });
    }
    return list;
}

void
InputManager::poll(utl::Time interval)
{
    m_pollInterval = interval;
    m_pollTimer.setInterval(int(interval.asMilliseconds()));

    // Only a running manager has anything to poll
    if (m_running) m_pollTimer.start();
}

void
InputManager::poll()
{
    // The caller takes over
    m_pollTimer.stop();

    pollGamepads();
    pollMouse();
}

void
InputManager::pollGamepads()
{
    m_sdl.poll();
}

void
InputManager::pollMouse()
{
#ifdef __APPLE__
    if (!m_captureMouse) return;

    int32_t dx = 0, dy = 0;
    CGGetLastMouseDelta(&dx, &dy);

    if (m_delegate && (dx != 0 || dy != 0)) {

        auto pos = QCursor::pos();
        recordMouseMotion(QDateTime::currentMSecsSinceEpoch(),
                        pos.x(), pos.y(), dx, dy);
    }
#endif
}

void
InputManager::setCaptureMouse(bool value)
{
    if (m_captureMouse != value) {

        m_captureMouse = value;

#ifdef __APPLE__
        // A Qt window/item cursor is not enough on macOS: QQuickWindow
        // recomputes the cursor on every mouse move (the hovered MouseArea
        // reclaims its own cursor), so a blanked Qt cursor reappears the
        // instant the mouse moves. CGDisplayHideCursor() hides the cursor
        // below Qt's cursor-rect layer via a hide-count that survives those
        // recomputes; it must be balanced 1:1 with CGDisplayShowCursor().
        //
        // The cursor is also detached from the mouse while captured, so it
        // stays where it is and the motion is read as hardware deltas (see
        // mouseEventFilter()). That replaces warping it back to the window
        // center, whose echo event would cancel the motion. The association
        // must be restored on release, or the mouse stays dead.
        if (value) {
            CGDisplayHideCursor(kCGDirectMainDisplay);
            CGAssociateMouseAndMouseCursorPosition(false);

            // The delta accumulated so far predates the capture; read it
            // away so the first event doesn't jump.
            int32_t dx, dy;
            CGGetLastMouseDelta(&dx, &dy);
        } else {
            CGAssociateMouseAndMouseCursorPosition(true);
            CGDisplayShowCursor(kCGDirectMainDisplay);
        }
#else
        if (m_captureWindow) {
            if (value) {
                m_captureWindow->setCursor(Qt::BlankCursor);
            } else {
                m_captureWindow->unsetCursor();
            }
        }
#endif

        emit captureMouseChanged();
    }
}

void
InputManager::setCaptureKeyboard(bool value)
{
    if (m_captureKeyboard != value) {

        m_captureKeyboard = value;

        // The releases may go to another window, which would leave the keys stuck
        if (!value) releaseEmulationKeys();

        emit captureKeyboardChanged();
    }
}

void
InputManager::releaseEmulationKeys()
{
    const u64 now = QDateTime::currentMSecsSinceEpoch();

    for (int port = 0; port < 2; port++) {

        auto *device = port == 0 ? getPort0Device() : getPort1Device();
        if (!device || !device->hasEmulationKeys()) continue;

        switch (device->type) {

            case GamepadType::Mouse:

                for (int i = 0; i < 3; i++) {
                    if (std::exchange(device->state[i], false)) recordMouseButtonEvent(port, now, i, false);
                }
                break;

            case GamepadType::Joystick:

                std::fill(std::begin(device->state), std::end(device->state), false);
                std::fill(std::begin(device->pad.buttons), std::end(device->pad.buttons), false);
                recordJoystickEvent(port, now, device->state, device->pad.buttons);
                break;

            default:
                break;
        }
    }
}

bool
InputManager::editingText()
{
    /* Whether a keystroke belongs to something being typed into.
     *
     * Capturing the keyboard means swallowing every key before it reaches
     * the focused item (see the filters below), which is right while the
     * user is driving the virtual machine and wrong the moment a text field
     * in the same window has the focus -- a name to type into the disk
     * creator, a value in a dialog. The window is active and RetroShell is
     * closed either way, so the capture flag alone cannot tell the two
     * apart.
     *
     * Asked of the focus object rather than answered from a list of types:
     * Qt::ImEnabled is what every text-entry item reports (and what Qt
     * itself consults to decide whether to raise a virtual keyboard), so
     * this covers TextField, TextArea, an editable ComboBox's inner input
     * and anything else built on TextInput, without this file knowing about
     * any of them.
     */
    auto *focus = QGuiApplication::focusObject();
    if (!focus) return false;

    QInputMethodQueryEvent query(Qt::ImEnabled);
    QCoreApplication::sendEvent(focus, &query);

    return query.value(Qt::ImEnabled).toBool();
}

void
InputManager::updateDevices()
{
    m_devices.clear();

    //
    // Add default devices
    //

    Gamepad pad;

    // Add a device that represents an unconnected port
    pad.name = "None";
    pad.type = GamepadType::None;
    m_devices.push_back(pad);

    // Add mouse
    pad.name = "Mouse";
    pad.type = GamepadType::Mouse;
    pad.keys[0] = preferences().getMButton1Key();
    pad.keys[1] = preferences().getMButton2Key();
    pad.keys[2] = preferences().getMButton3Key();
    m_devices.push_back(pad);

    // Add first keyboard joystick
    pad.name = "Keymap 1";
    pad.type = GamepadType::Joystick;
    pad.keys[0] = preferences().getKeyset1Up();
    pad.keys[1] = preferences().getKeyset1Down();
    pad.keys[2] = preferences().getKeyset1Left();
    pad.keys[3] = preferences().getKeyset1Right();
    pad.keys[4] = preferences().getKeyset1Fire();
    for (int i = 0; i < 6; i++) pad.keys[5 + i] = preferences().getPadKey(0, i);
    m_devices.push_back(pad);

    // Add second keyboard joystick
    pad.name = "Keymap 2";
    pad.type = GamepadType::Joystick;
    pad.keys[0] = preferences().getKeyset2Up();
    pad.keys[1] = preferences().getKeyset2Down();
    pad.keys[2] = preferences().getKeyset2Left();
    pad.keys[3] = preferences().getKeyset2Right();
    pad.keys[4] = preferences().getKeyset2Fire();
    for (int i = 0; i < 6; i++) pad.keys[5 + i] = preferences().getPadKey(1, i);
    m_devices.push_back(pad);

    //
    // Add SDL devices
    //

    /* Reconcile SDL with the stored mappings first, so the copies taken
     * below carry the right one. This runs on every device change and on
     * every devicesPrefsChanged, which is what makes an edit made in the Hub
     * land in the SiC64 instances: the Hub broadcasts the settings group,
     * each instance reloads it, and ends up here.
     */
    m_sdl.applyStoredMappings();

    const QMap<int, Gamepad> &sdlPads = m_sdl.m_gamePads;

    for (auto it = sdlPads.begin(); it != sdlPads.end(); ++it) {
        m_devices.append(it.value());
    }

    // Notify the UI. The port info is derived from these devices, so it has
    // to be announced as well -- devicesChanged alone does not cover it.
    emit devicesChanged();
    emit port0InfoChanged();
    emit port1InfoChanged();
}

void
InputManager::updateMapping(int nr, const QString &mappingLogic)
{
    Gamepad *dev = getDevice(nr);
    if (!dev || dev->sdlid == -1) return;

    // Assemble the full mapping string: [GUID],[Name],[Mapping-Logic]
    const QString mapping =
        QString("%1,%2,%3").arg(dev->guidString, dev->sdlName, mappingLogic);

    /* Persist rather than apply. Writing the preference emits
     * devicesPrefsChanged, which brings our own SDL database in line (see
     * updateDevices) and, in the Hub, is broadcast to every running SiC64 so
     * each of them does the same. A mapping edited here therefore reaches
     * the emulators and survives a restart through one and the same path.
     */
    preferences().setGamepadMapping(dev->guidString, mapping);
}

void
InputManager::resetMapping(int nr)
{
    Gamepad *dev = getDevice(nr);
    if (!dev || dev->sdlid == -1) return;

    // Dropping the override puts the device back on its own mapping
    preferences().setGamepadMapping(dev->guidString, "");
}

QVariantMap
InputManager::getDeviceInfo(int deviceIndex)
{
    QVariantMap info;

    if (Gamepad *dev = getDevice(deviceIndex)) {

        info["type"] = dev->typeString();

        if (!dev || dev->type == GamepadType::None) {
            info["status"] = "Disconnected";
            return info;
        }

        info["status"] = "Connected";
        info["name"] = dev->name;
        info["sdlName"] = dev->sdlName;

        if (dev->sdlid != -1) {

            info["sdlid"] = dev->sdlid;
            info["vendorId"] = dev->vendorId;
            info["productId"] = dev->productId;
            info["productVersion"] = dev->productVersion;
            info["guid"] = dev->guidString;
            info["mapping"] = dev->mappingLogic();

            // Lets the UI mark an edited mapping and offer to undo it
            info["customMapping"] =
                !preferences().getGamepadMapping(dev->guidString).isEmpty();
        }

        for (int i = 0; i < int(dev->keys.size()); ++i) {

            /* An engaged optional is not proof of an assignment: the slots are
             * filled from the preferences, which may well hold an unassigned
             * key -- (-1,-1) fresh, or (0,0) in a settings file written by an
             * older build. Reporting those verbatim made the UI show a keycode
             * of 0 with a blank name. Qt::Key values are all positive, so that
             * is the test for "really assigned".
             */
            const auto &key = dev->keys[i];

            if (key && key->qKey > 0) {

                auto qKey = key->qKey;
                auto pKey = key->pKey;

                info[QString("key%1").arg(i)] = qKey;
                info[QString("virtualkey%1").arg(i)] = pKey;
                info[QString("keyname%1").arg(i)] = key->name();
                info[QString("keycodename%1").arg(i)] = pKey != -1 ? pKey : qKey;

            } else {

                info[QString("key%1").arg(i)] = -1;
                info[QString("virtualkey%1").arg(i)] = -1;
                info[QString("keyname%1").arg(i)] = "NONE";
                info[QString("keycodename%1").arg(i)] = -1;
            }
        }
    }

    return info;
}

bool
InputManager::eventFilter(QObject *object, QEvent *event)
{
    switch (event->type()) {

        case QEvent::MouseMove:

            return mouseEventFilter(object, static_cast<QMouseEvent *>(event));

        case QEvent::MouseButtonPress:
        case QEvent::MouseButtonRelease:

            return mouseButtonEventFilter(object, static_cast<QMouseEvent *>(event));

        case QEvent::KeyPress:

            return keyDownEventFilter(object, static_cast<QKeyEvent *>(event));

        case QEvent::KeyRelease:

            return keyUpEventFilter(object, static_cast<QKeyEvent *>(event));

        default:
            break;
    }

    return QObject::eventFilter(object, event);
}

bool
InputManager::mouseEventFilter(QObject *object, QMouseEvent *event)
{
    static QPointF lastPos = event->globalPosition();

    if (m_delegate) {

#ifdef __APPLE__
        // While captured, the motion is polled (see poll())
        if (m_captureMouse) return true;
#endif

        auto current = event->globalPosition();
        auto x       = static_cast<float>(current.x());
        auto y       = static_cast<float>(current.y());
        auto dx      = x - static_cast<float>(lastPos.x());
        auto dy      = y - static_cast<float>(lastPos.y());

        lastPos = current;

        recordMouseMotion(event->timestamp(), x, y, dx, dy);

#ifndef __APPLE__
        if (m_captureMouse) {

            m_delegate->warpToCenter();
            return true;
        }
#endif
    }

    return QObject::eventFilter(object, event);
}

bool
InputManager::mouseButtonEventFilter(QObject *obj, QMouseEvent *event)
{
    if (m_delegate) {

        bool down = event->type() == QEvent::MouseButtonPress;

        auto mappedButton = [](Qt::MouseButton btn) -> int {
            if (btn == Qt::LeftButton) return 0;
            if (btn == Qt::MiddleButton) return 1;
            if (btn == Qt::RightButton) return 2;
            return -1;
        };

        if (auto button = mappedButton(event->button()); button != -1) {

            if (auto *device = getPort0Device(); device->type == GamepadType::Mouse) {
                recordMouseButtonEvent(0, event->timestamp(), button, down);
            }
            if (auto *device = getPort1Device(); device->type == GamepadType::Mouse) {
                recordMouseButtonEvent(1, event->timestamp(), button, down);
            }

            if (m_captureMouse) return true;
        }
    }

    return QObject::eventFilter(obj, event);
}

bool
InputManager::keyDownEventFilter(QObject *obj, QKeyEvent *event)
{
    // Who the key belongs to, asked once and used for both decisions below
    // (feeding the machine, and swallowing the event).
    const bool capture = m_captureKeyboard && !editingText();

    if (m_delegate && !isRepeat(event)) {

        rememberEvent(event);

        if (event->key() == Qt::Key_CapsLock) {

            m_delegate->capsLock(true);
            return true;
        }

        std::optional<uint> newQKey = event->key();
        std::optional<uint> newPKey = physicalKeyCode(event);
        auto newMods = m_mods;

        newMods.leftShift |= leftShift(event);
        newMods.rightShift |= rightShift(event);
        newMods.leftCtrl |= leftCtrl(event);
        newMods.rightCtrl |= rightCtrl(event);
        newMods.leftAlt |= leftAlt(event);
        newMods.rightAlt |= rightAlt(event);
        newMods.leftMeta |= leftMeta(event);
        newMods.rightMeta |= rightMeta(event);

        m_qKey = newQKey;
        m_pKey = newPKey;
        m_sKey = event->text();
        m_mods = newMods;
        emit keyChanged();

        // printf("Key down event filter: %x %x %x\n", m_qKey, m_pKey, m_mods.bits());

        if (auto combo = keyCombo(event)) {

            switch (*combo) {

                case KeyCombo::CtrlAltL:

                    m_delegate->keyCombo(KeyCombo::CtrlAltL, ++m_ctrlAltL);
                    break;

                case KeyCombo::CtrlAltR:

                    m_delegate->keyCombo(KeyCombo::CtrlAltR, ++m_ctrlAltR);
                    break;

                case KeyCombo::CtrlMetaL:

                    m_delegate->keyCombo(KeyCombo::CtrlMetaL, ++m_ctrlMetaL);
                    break;

                case KeyCombo::CtrlMetaR:

                    m_delegate->keyCombo(KeyCombo::CtrlMetaR, ++m_ctrlMetaR);
                    break;

                default:
                    break;
            }

        } else if (capture) {

            /* Only while the emulator owns the keyboard.
             *
             * m_captureKeyboard decides who a keystroke belongs to, and it has
             * to gate this as well as the consumption below -- the two are the
             * same question asked twice. Gating only the consumption would let
             * a keystroke reach the app *and* the virtual machine: typing a
             * RetroShell command would type it into the running C64 too, and
             * WASD in any text field would nudge the joystick.
             */

            // Check if the pressed key is an emulation key
            bool isEmuKey = emulationKeyFilter(0, event, true) || emulationKeyFilter(1, event, true);

            if (!isEmuKey || !preferences().getDisconnectEmulationKeys()) {

                m_delegate->keyDown(event, m_mods);
            }
        }
    }

    return capture || QObject::eventFilter(obj, event);
}

bool
InputManager::keyUpEventFilter(QObject *obj, QKeyEvent *event)
{
    const bool capture = m_captureKeyboard && !editingText();

    if (m_delegate && !isRepeat(event)) {

        rememberEvent(event);

        if (event->key() == Qt::Key_CapsLock) {

            m_delegate->capsLock(false);
            return true;
        }

        std::optional<uint> newQKey = { };
        std::optional<uint> newPKey = { };
        auto newMods = m_mods;

        if ((event->modifiers() & Qt::ShiftModifier) == 0)
            newMods.leftShift = newMods.rightShift = false;
        if ((event->modifiers() & Qt::ControlModifier) == 0)
            newMods.leftCtrl = newMods.rightCtrl = false;
        if ((event->modifiers() & Qt::AltModifier) == 0)
            newMods.leftAlt = newMods.rightAlt = false;
        if ((event->modifiers() & Qt::MetaModifier) == 0)
            newMods.leftMeta = newMods.rightMeta = false;

        m_qKey = newQKey;
        m_pKey = newPKey;
        m_sKey = "";
        m_mods = newMods;
        emit keyChanged();

        // printf("Key up event filter: %x %x %x\n", m_qKey, m_pKey, m_mods.bits());

        if (m_ctrlAltL || m_ctrlAltR || m_ctrlMetaL || m_ctrlMetaR) {

            if (m_ctrlAltL && !m_mods.ctrl() && !m_mods.leftAlt) {
                m_delegate->keyCombo(KeyCombo::CtrlAltL, (m_ctrlAltL = 0));
            } else if (m_ctrlAltR && !m_mods.ctrl() && !m_mods.rightAlt) {
                m_delegate->keyCombo(KeyCombo::CtrlAltR, (m_ctrlAltR = 0));
            } else if (m_ctrlMetaL && !m_mods.ctrl() && !m_mods.leftMeta) {
                m_delegate->keyCombo(KeyCombo::CtrlMetaL, (m_ctrlMetaL = 0));
            } else if (m_ctrlMetaR && !m_mods.ctrl() && !m_mods.rightMeta) {
                m_delegate->keyCombo(KeyCombo::CtrlMetaR, (m_ctrlMetaR = 0));
            }

        } else {

            /* Deliberately NOT gated on m_captureKeyboard, unlike the matching
             * block in keyDownEventFilter.
             *
             * Capture can be withdrawn between a press and its release -- open
             * RetroShell with a key held down and that is exactly what happens.
             * Swallowing the release would leave that key stuck down in the
             * virtual machine with nothing to ever lift it. Releasing a key the
             * machine never saw pressed is harmless by comparison, so the
             * asymmetry falls on the safe side.
             */

            // Check if the pressed key is an emulation key
            bool isEmuKey = emulationKeyFilter(0, event, false) || emulationKeyFilter(1, event, false);

            if (!isEmuKey || !preferences().getDisconnectEmulationKeys()) {

                m_delegate->keyUp(event, m_mods);
            }
        }
    }

    /* Consumed on the same terms as the press, so that a key typed into a
     * text field reaches it. The delegate above still hears the release
     * either way -- that is the point of the block above.
     */
    return capture || QObject::eventFilter(obj, event);
}

bool
InputManager::emulationKeyFilter(int port, QKeyEvent *event, bool down)
{
    if (auto *device = port == 0 ? getPort0Device() : getPort1Device()) {

        auto qKey = event->key();
        auto pKey = physicalKeyCode(event);
        auto time = event->timestamp();

        if (auto nr = device->isEmulationKey(qKey, pKey)) {

            switch (device->type) {

                case GamepadType::Mouse:

                    // printf("MOUSE EMULATION KEY %d hit\n", *nr);

                    if (*nr < 3) {
                        device->state[*nr] = down;
                        recordMouseButtonEvent(port, time, *nr, down);
                    }
                    break;

                case GamepadType::Joystick:

                    // printf("JOYSTICK EMULATION KEY %d hit\n", *nr);

                    if (*nr <= 4) {

                        device->state[*nr] = down;

                    } else {

                        device->pad.buttons[*nr - 5] = down;

                        // Other joysticks don't have these buttons. The key remains usable.
                        if (!isCD32Pad(port)) return false;
                    }
                    recordJoystickEvent(port, time, device->state, device->pad.buttons);
                    break;

                default:
                    break;
            }

            return true;
        }
    }
    return false;
}

std::optional<KeyCombo>
InputManager::keyCombo(QKeyEvent *event) const
{
    if (event->modifiers() & Qt::ControlModifier) {

        if (leftAlt(event)) return KeyCombo::CtrlAltL;
        if (rightAlt(event)) return KeyCombo::CtrlAltR;
        if (leftMeta(event)) return KeyCombo::CtrlMetaL;
        if (rightMeta(event)) return KeyCombo::CtrlMetaR;
    }

    return { };
}

bool
InputManager::isRepeat(QKeyEvent *event) const
{
    return event->type() == m_latestType && m_latestKey == physicalKeyCode(event);
}

void
InputManager::rememberEvent(QKeyEvent *event)
{
    m_latestType = event->type();
    m_latestKey = physicalKeyCode(event);
}

void
InputManager::recordMouseMotion(u64 timestamp, float x, float y, float dx, float dy)
{
    if (shakeDetector.isShaking(dx) && m_delegate) {
        m_delegate->shakeDetected();
    }

    /* Apply the sensitivity to the relative motion only.
     *
     * mouseXY() gets the unscaled position: it is an absolute screen
     * coordinate, and scaling it would displace the pointer rather than
     * speed it up. Shake detection above stays on the raw deltas too, so
     * the setting cannot make "shake to release the mouse" easier or
     * harder to trigger than it is with the pointer itself.
     */
    auto sens = preferences().getMouseSensitivity();
    auto sdx  = sens * dx;
    auto sdy  = sens * dy;

    for (int port = 0; port < 2; port++) {

        auto *device = port == 0 ? getPort0Device() : getPort1Device();
        if (device->type != GamepadType::Mouse) continue;

        auto &state = m_portState[port];
        state.x = x;
        state.y = y;
        state.dx = sdx;
        state.dy = sdy;
        state.moved = true;
    }

    dispatch(timestamp);

    m_mouseRestTimer.start();
}

void
InputManager::recordMouseButtonEvent(int port, u64 timestamp, int button, bool down)
{
    if (button < 0 || button >= 3) return;

    m_portState[port].mb[button] = down;
    dispatch(timestamp);
}

void
InputManager::recordJoystickEvent(int port, u64 timestamp, const bool state[5], const bool buttons[6])
{
    std::copy(state, state + 5, m_portState[port].joy);

    // Only CD32 pads have more buttons
    bool cd32 = isCD32Pad(port);
    for (int i = 0; i < 6; i++) m_portState[port].pad[i] = cd32 && buttons[i];

    dispatch(timestamp);
}

void
InputManager::recordGamepadEvent(u64 timestamp, const Gamepad &device)
{
    auto &pad = device.pad;

    for (int port = 0; port < 2; port++) {

        auto *connected = port == 0 ? getPort0Device() : getPort1Device();
        if (connected != &device) continue;

        // The stick and the direction pad can both be used
        bool joy[5];
        for (int i = 0; i < 4; i++) joy[i] = pad.stick[i] || pad.dpad[i];
        joy[4] = isCD32Pad(port) ? pad.red : pad.fire;

        recordJoystickEvent(port, timestamp, joy, pad.buttons);
    }
}

void
InputManager::dispatch(u64 timestamp)
{
    bool mouseChanged = false;
    bool joystickChanged = false;

    for (int port = 0; port < 2; port++) {

        auto &state = m_portState[port];
        auto &prev = m_prevPortState[port];

        // Mouse movement
        if (state.moved) {

            mouseChanged = true;

            if (m_delegate) {
                m_delegate->mouseXY(port, timestamp, state.x, state.y);
                m_delegate->mouseDxDy(port, timestamp, state.dx, state.dy);
            }
        }

        // Mouse buttons
        for (int button = 0; button < 3; button++) {

            if (state.mb[button] == prev.mb[button]) continue;

            mouseChanged = true;
            prev.mb[button] = state.mb[button];

            if (m_delegate) m_delegate->mouseButton(port, timestamp, button, state.mb[button]);
        }

        // Joystick
        if (!std::equal(state.joy, state.joy + 5, prev.joy)) {

            joystickChanged = true;

            bool before[5];
            std::copy(prev.joy, prev.joy + 5, before);
            std::copy(state.joy, state.joy + 5, prev.joy);

            if (m_delegate) m_delegate->joystickMotion(port, timestamp, state.joy, before);
        }

        // Additional buttons of a CD32 pad
        for (int button = 0; button < 6; button++) {

            if (state.pad[button] == prev.pad[button]) continue;

            prev.pad[button] = state.pad[button];

            if (m_delegate) m_delegate->padButton(port, timestamp, PadButton(button), state.pad[button]);
        }

        state.moved = false;
    }

    if (mouseChanged) emit mouseStateChanged();
    if (joystickChanged) emit joystickStateChanged();
}

void
InputManager::sdlAxisEvent(int sdlid, u64 timestamp, int axis, int value, float normalize)
{
    // printf("axisEvent: %llu axis: %d value: %d normalized: %f\n", timestamp, axis, value, normalize);

    if (auto *device = getSdlDevice(sdlid)) {

        auto &stick = device->pad.stick;

        switch (axis) {

            case SDL_GAMEPAD_AXIS_LEFTY:

                stick[0] = normalize < -0.5;
                stick[1] = normalize > 0.5;
                break;

            case SDL_GAMEPAD_AXIS_LEFTX:

                stick[2] = normalize < -0.5;
                stick[3] = normalize > 0.5;
                break;

            default:
                return;
        }

        recordGamepadEvent(timestamp, *device);
    }
}

void
InputManager::sdlMotionEvent(int id, u64 timestamp, char state[5])
{
}

void
InputManager::sdlButtonEvent(int sdlid, u64 timestamp, int button, bool down)
{
    // printf("buttonEvent: %llu button: %d down: %d\n", timestamp, button, down);

    if (auto *device = getSdlDevice(sdlid)) {

        auto &pad = device->pad;

        // The direction pad acts like the stick, all other buttons fire
        switch (button) {

            case SDL_GAMEPAD_BUTTON_DPAD_UP:    pad.dpad[0] = down; break;
            case SDL_GAMEPAD_BUTTON_DPAD_DOWN:  pad.dpad[1] = down; break;
            case SDL_GAMEPAD_BUTTON_DPAD_LEFT:  pad.dpad[2] = down; break;
            case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: pad.dpad[3] = down; break;

            default:
                pad.fire = down;
        }

        // Additional functions on a CD32 pad
        switch (button) {

            case SDL_GAMEPAD_BUTTON_SOUTH:          pad.red = down; break;
            case SDL_GAMEPAD_BUTTON_EAST:           pad.buttons[int(PadButton::Blue)] = down; break;
            case SDL_GAMEPAD_BUTTON_WEST:           pad.buttons[int(PadButton::Green)] = down; break;
            case SDL_GAMEPAD_BUTTON_NORTH:          pad.buttons[int(PadButton::Yellow)] = down; break;
            case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:  pad.buttons[int(PadButton::Rewind)] = down; break;
            case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: pad.buttons[int(PadButton::Forward)] = down; break;
            case SDL_GAMEPAD_BUTTON_START:          pad.buttons[int(PadButton::Play)] = down; break;

            default:
                break;
        }

        recordGamepadEvent(timestamp, *device);
    }
}
