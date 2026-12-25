// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "ShaderModel.h"
#include "Debugger.h"
#include "ShaderLibrary.h"

#include <QFile>
#include <QSaveFile>

using namespace shaderlib;

template <typename Func> static void
forEachPreprocessingGroup(Func func)
{
    func(ShaderLibrary::resamplerSettings());
}

template <typename Func> static void
forEachPostprocessingGroup(Func func)
{
    func(Debugger::settings());
}

// Applies a function to the groups that apply to all shaders
template <typename Func> static void
forEachGeneralGroup(Func func)
{
    func(ShaderLibrary::resamplerSettings());
    func(Debugger::settings());
}

// Applies a function to the groups of a shader
template <typename Func> static void
forEachShaderGroup(const std::string &shader, Func func)
{
    if (auto *entry = ShaderLibrary::find(shader)) for (auto &group : entry->groups) func(group);
}

// Applies a function to all groups
template <typename Func> static void
forEachGroup(const std::string &shader, Func func)
{
    forEachGeneralGroup(func);
    forEachShaderGroup(shader, func);
}

static QVariantMap
describe(const Setting &setting)
{
    QVariantMap result {

        { "key", QString::fromStdString(setting.key) },
        { "title", QString::fromStdString(setting.title) },
        { "min", setting.min },
        { "max", setting.max },
        { "step", setting.step }
    };

    QStringList names;
    QVariantList tags;
    for (auto &[name, tag] : setting.items) {

        names << QString::fromStdString(name);
        tags << tag;
    }
    result["names"] = names;
    result["tags"] = tags;

    return result;
}

static QVariantMap
describe(const SettingGroup &group)
{
    QVariantList settings;
    for (auto &setting : group.settings) {

        // The check box of the group shows this setting
        if (setting.key != group.enableKey) settings << describe(setting);
    }

    return {

        { "title", QString::fromStdString(group.title) },
        { "enableKey", QString::fromStdString(group.enableKey) },
        { "settings", settings }
    };
}

void
ShaderModel::setPairs(const Pairs &pairs)
{
    update(Settings::fromPairs(pairs));
}

bool
ShaderModel::update(const Settings &settings)
{
    if (settings == m_settings) return false;

    const bool newShader = settings.shader() != m_settings.shader();
    m_settings = settings;

    // Update the values first. The controls of the new shader read them.
    emit changed();
    if (newShader) emit shaderChanged();

    return true;
}

void
ShaderModel::reportEdit(const std::string &key)
{
    const auto pairs = m_settings.pairs();
    const auto it = pairs.find(key);

    emit valueEdited(QString::fromStdString(key),
                     it == pairs.end() ? QString() : QString::fromStdString(it->second));
}

QStringList
ShaderModel::shaders() const
{
    QStringList result;
    for (auto &entry : ShaderLibrary::shaders()) result << QString::fromStdString(entry.name);
    return result;
}

int
ShaderModel::shader() const
{
    const auto &shaders = ShaderLibrary::shaders();

    for (size_t i = 0; i < shaders.size(); i++) {
        if (shaders[i].id == m_settings.shader()) return int(i);
    }
    return 0;
}

void
ShaderModel::setShader(int index)
{
    const auto &shaders = ShaderLibrary::shaders();
    if (index < 0 || index >= int(shaders.size())) return;

    auto settings = m_settings;
    settings.setShader(shaders[size_t(index)].id);
    if (update(settings)) reportEdit("SHADER");
}

QVariantList
ShaderModel::preprocessingGroups() const
{
    QVariantList result;
    forEachPreprocessingGroup([&](const SettingGroup &group) { result << describe(group); });
    return result;
}

QVariantList
ShaderModel::postprocessingGroups() const
{
    QVariantList result;
    forEachPostprocessingGroup([&](const SettingGroup &group) { result << describe(group); });
    return result;
}

QString
ShaderModel::description() const
{
    return QString::fromStdString(ShaderLibrary::shaders()[size_t(shader())].description);
}

QVariantList
ShaderModel::generalGroups() const
{
    QVariantList result;
    forEachGeneralGroup([&](const SettingGroup &group) { result << describe(group); });
    return result;
}

QVariantList
ShaderModel::shaderGroups() const
{
    QVariantList result;
    forEachShaderGroup(m_settings.shader(), [&](const SettingGroup &group) { result << describe(group); });
    return result;
}

QVariantMap
ShaderModel::values() const
{
    QVariantMap result;

    forEachGroup(m_settings.shader(), [&](const SettingGroup &group) {
        for (auto &setting : group.settings) {
            result[QString::fromStdString(setting.key)] = m_settings.get(setting.key);
        }
    });
    return result;
}

QVariantMap
ShaderModel::texts() const
{
    QVariantMap result;

    forEachGroup(m_settings.shader(), [&](const SettingGroup &group) {
        for (auto &setting : group.settings) {

            const auto value = m_settings.get(setting.key);
            const auto text = setting.format ? setting.format(value) : Settings::toString(value);
            result[QString::fromStdString(setting.key)] = QString::fromStdString(text);
        }
    });
    return result;
}

QVariantMap
ShaderModel::available() const
{
    QVariantMap result;

    forEachGroup(m_settings.shader(), [&](const SettingGroup &group) {

        const bool enabled = group.enableKey.empty() || m_settings.getBool(group.enableKey);

        for (auto &setting : group.settings) {
            result[QString::fromStdString(setting.key)] =
                enabled && (!setting.available || setting.available(m_settings));
        }
    });
    return result;
}

void
ShaderModel::set(const QString &key, float value)
{
    auto settings = m_settings;
    settings.set(key.toStdString(), value);
    if (update(settings)) reportEdit(key.toStdString());
}

void
ShaderModel::resetShader()
{
    auto settings = m_settings;
    settings.resetShader();
    if (update(settings)) emit allEdited();
}

void
ShaderModel::reset()
{
    update(Settings());

    // The core may contain settings that are unknown to this app. Remove them, too.
    emit allEdited();
}

QString
ShaderModel::load(const QUrl &url)
{
    QFile file(url.toLocalFile());
    if (!file.open(QIODevice::ReadOnly)) return file.errorString();

    try {

        auto settings = Settings::fromText(file.readAll().toStdString());

        // The texture debugger is not part of the file. Keep its settings.
        for (auto &setting : Debugger::settings().settings) {
            settings.set(setting.key, m_settings.get(setting.key));
        }
        if (update(settings)) emit allEdited();

    } catch (const std::exception &e) {

        return QString::fromUtf8(e.what());
    }
    return "";
}

QString
ShaderModel::save(const QUrl &url) const
{
    QSaveFile file(url.toLocalFile());
    if (!file.open(QIODevice::WriteOnly)) return file.errorString();

    file.write(QByteArray::fromStdString(m_settings.text()));
    return file.commit() ? "" : file.errorString();
}
