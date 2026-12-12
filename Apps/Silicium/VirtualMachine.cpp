// -----------------------------------------------------------------------------
// This file is part of Silicium
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "VirtualMachine.h"
#include "Logger.h"
#include <stdio.h>

std::unique_ptr<VirtualMachine>
VirtualMachine::make(const std::filesystem::path &path)
{
    return std::make_unique<VirtualMachine>(std::make_unique<RVMFile>(path));
}

void
VirtualMachine::reload()
{
    /* The UUIDs stay the same, as they are derived from the machine's location
     * and the names of its files (see RVMFile::assignUUIDs).
     */
    rvm->readManifest();
}

SnapshotInfo *
VirtualMachine::lookupSnapshot(utl::UUID uuid)
{
    return getManifest().lookupSnapshot(uuid);
}

SnapshotInfo *
VirtualMachine::lookupLatestSnapshot()
{
    return getManifest().lookupLatestSnapshot();
}

void
VirtualMachine::persist() const
{
    LogTask task("Persisting virtual machine...");

    rvm->persist();
}

void
VirtualMachine::rename(const std::string &name)
{
    LogTask task("Renaming virtual machine...");

    auto &manifest = getManifest();

    if (isReadOnly())
        throw ImageError(ImageError::VM_READ_ONLY);

    manifest.name = name;
    persist();
}

void
VirtualMachine::renameSnapshot(utl::UUID uuid, const std::string &name)
{
    LogTask task("Renaming snapshot...");

    auto &manifest = getManifest();

    if (auto *snap = manifest.lookupSnapshot(uuid)) {

        if (isReadOnly())
            throw ImageError(ImageError::VM_READ_ONLY);

        snap->name = name;
        persist();
    }
}

bool
VirtualMachine::deleteSnapshot(utl::UUID uuid)
{
    auto &manifest = getManifest();

    if (isReadOnly())
        throw ImageError(ImageError::VM_READ_ONLY);

    return deleteSnapshot(manifest.lookupSnapshot(uuid));
}

bool
VirtualMachine::deleteSnapshot(const SnapshotInfo *info)
{
    LogTask task("Deleting snapshot...");

    auto &manifest = getManifest();

    if (isReadOnly())
        throw ImageError(ImageError::VM_READ_ONLY);

    if (info) {

        auto binary = root() / RVMFile::snapshotDir / info->binary;
        auto screenshot = root() / RVMFile::snapshotDir / info->screenshot;

        if (manifest.removeSnapshot(info->uuid)) {

            // Remove snapshot files
            std::error_code ec;
            std::filesystem::remove(binary, ec);
            std::filesystem::remove(screenshot, ec);

            // Update the RVM
            persist();

            return true;
        }
    }

    return false;
}