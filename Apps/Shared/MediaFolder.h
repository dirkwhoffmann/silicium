// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "utl/io.h"
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QObject>
#include <QStringList>
#include <QUrl>

/* The media folder of a virtual machine (see RVMFile::mediaDir). It holds the
 * media that belong to the machine, whether they are inserted or not. The user
 * may change the folder in Finder at any time, so it is watched.
 */
class MediaFolder : public QObject {

    Q_OBJECT

public:

    /* Every disc has a folder of its own, because the image may consist of
     * several files (see RVMFile::importDisc). All other media are single files.
     */
    enum class Layout { FILES, DISCS };

private:

    Layout m_layout;

    // The location (empty if there is no machine)
    utl::fs::path m_path;

    // The suffixes of the files to list
    QStringList m_suffixes;

    // The URLs of the files, sorted naturally
    QStringList m_files;

    QFileSystemWatcher m_watcher;

public:

    MediaFolder(const QStringList &suffixes, Layout layout = Layout::FILES);

    const QStringList &files() const { return m_files; }

    // Checks if a file resides in this folder
    bool contains(const QUrl &url) const;

    // Selects the machine
    void setMachine(const utl::fs::path &rvm);

    // Reads the folder
    void refresh();

    /* Copies a file into the folder, which is created if necessary. If the file
     * is an archive, all suitable files inside are added. Files the folder
     * already contains (same contents, same name apart from the number
     * added to keep it unique) are skipped. Throws on error.
     */
    void add(const QUrl &url);

    // Opens the folder in Finder, creating it if necessary. Throws on error.
    void browse();

signals:

    void changed();

private:

    // Checks if the folder contains the file
    bool holdsCopy(const utl::fs::path &file) const;

    // Returns the disc images in a folder. Only the CUE sheet counts if there is one.
    static QFileInfoList findDiscs(const QString &folder);

    // Creates the folder. Throws on error.
    void create();
};
