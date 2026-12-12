// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Controller.h"
#include <QFile>
#include <QRegularExpression>
#include <QStandardPaths>
#include <stdexcept>

Controller::Controller(QObject *parent) : QObject(parent)
{

}

QString
Controller::errorText(std::exception_ptr exception)
{
    if (!exception) return { };

    try {
        std::rethrow_exception(exception);
    } catch (const std::exception &e) {
        return QString::fromUtf8(e.what());
    } catch (...) {
        return tr("Unknown error");
    }
}

void
Controller::reportMissingStartupScript()
{
    emit showNotification(tr("Startup script not saved"),
                          tr("The saved virtual machine has no startup script. What the script has "
                             "started won't start automatically anymore. Save a snapshot to "
                             "return to the current state later."));
}

QUrl
Controller::proposeSaveAsUrl(const std::filesystem::path &rvm, const QString &name, bool readOnly)
{
    const auto folder = readOnly || rvm.empty() ?
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) :
        QString::fromStdU16String(rvm.parent_path().u16string());

    // Machine names may contain characters that file names must not
    auto file = name.isEmpty() ? QString("Virtual Machine") : name;
    file.replace(QRegularExpression(R"([/\\:*?"<>|])"), "-");

    return QUrl::fromLocalFile(folder + "/" + file + ".rvm");
}

std::filesystem::path
Controller::prepareSaveAs(const QUrl &url, const std::filesystem::path &rvm)
{
    namespace fs = std::filesystem;

    if (!url.isLocalFile()) throw std::runtime_error("Not a local file: " + url.toString().toStdString());

    const auto path = fs::path(url.toLocalFile().toStdU16String());
    std::error_code ec;

    // Only replace what the user was asked about. The core adds a missing suffix.
    if (path.extension() == ".rvm" && fs::exists(path, ec) && !fs::equivalent(path, rvm, ec)) {

        QFile item(url.toLocalFile());
        if (!item.moveToTrash()) {
            throw std::runtime_error("The existing virtual machine could not be moved to the trash. " +
                                     item.errorString().toStdString());
        }
    }
    return path;
}
