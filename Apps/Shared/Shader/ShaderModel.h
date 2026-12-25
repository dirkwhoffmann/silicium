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
#include <QObject>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>

/* Makes the shader settings available to the settings panel (ShaderPanel.qml)
 *
 * The settings are stored in the emulator core, which doesn't know what they
 * mean. The controller of the app connects both sides:
 *
 *     - It calls setPairs() if the settings in the core have changed.
 *     - It passes the changes made by the user to the core (valueEdited(),
 *       allEdited()).
 *     - It passes the settings to the renderer (changed()).
 */
class ShaderModel : public QObject {

    Q_OBJECT

    // The current settings
    shaderlib::Settings m_settings;

  public:

    using Pairs = std::map<std::string, std::string>;

    explicit ShaderModel(QObject *parent = nullptr) : QObject(parent) { }

    const shaderlib::Settings &settings() const { return m_settings; }

    // Takes over the settings of the emulator core
    void setPairs(const Pairs &pairs);


    //
    // Properties for the settings panel
    //

    // Names of all shaders and the position of the selected one
    Q_PROPERTY(QStringList shaders READ shaders CONSTANT)
    Q_PROPERTY(int shader READ shader WRITE setShader NOTIFY shaderChanged)
    QStringList shaders() const;
    int shader() const;
    void setShader(int index);

    // Brief description of the selected shader
    Q_PROPERTY(QString description READ description NOTIFY shaderChanged)
    QString description() const;

    /* Descriptions of all settings: The groups that apply to all shaders
     * (resampler and texture debugger) and the groups of the selected shader.
     * Each group has a 'title', an 'enableKey' (may be empty), and 'settings'.
     * Each setting has a 'key', a 'title', and either 'min', 'max', and 'step',
     * or 'names' and 'tags'.
     */
    Q_PROPERTY(QVariantList preprocessingGroups READ preprocessingGroups CONSTANT)
    Q_PROPERTY(QVariantList postprocessingGroups READ postprocessingGroups CONSTANT)
    Q_PROPERTY(QVariantList generalGroups READ generalGroups CONSTANT)
    Q_PROPERTY(QVariantList shaderGroups READ shaderGroups NOTIFY shaderChanged)
    QVariantList preprocessingGroups() const;
    QVariantList postprocessingGroups() const;
    QVariantList generalGroups() const;
    QVariantList shaderGroups() const;

    // The current values, their textual representations, and whether they have an effect
    Q_PROPERTY(QVariantMap values READ values NOTIFY changed)
    Q_PROPERTY(QVariantMap texts READ texts NOTIFY changed)
    Q_PROPERTY(QVariantMap available READ available NOTIFY changed)
    QVariantMap values() const;
    QVariantMap texts() const;
    QVariantMap available() const;

    // Changes a value
    Q_INVOKABLE void set(const QString &key, float value);

    // Restores the defaults of the selected shader
    Q_INVOKABLE void resetShader();

    // Restores all defaults
    Q_INVOKABLE void reset();

    // Loads or saves a settings file. Returns an error message ("" on success).
    Q_INVOKABLE QString load(const QUrl &url);
    Q_INVOKABLE QString save(const QUrl &url) const;

  signals:

    // The settings have changed
    void changed();

    // Another shader has been selected
    void shaderChanged();

    // The user has changed a setting. The value is empty if it is the default.
    void valueEdited(const QString &key, const QString &value);

    // The user has replaced all settings
    void allEdited();

  private:

    // Installs new settings. Returns false if nothing has changed.
    bool update(const shaderlib::Settings &settings);

    // Passes a single setting to the core
    void reportEdit(const std::string &key);
};
