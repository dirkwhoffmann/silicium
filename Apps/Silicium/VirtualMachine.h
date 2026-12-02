// -----------------------------------------------------------------------------
// This file is part of Silicium
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "SiObject.h"
#include "CapsuleFile.h"

using retro::vault::CapsuleFile;
using retro::vault::Manifest;
using retro::vault::SnapshotInfo;

class VirtualMachine : public SiObject {

    // The associated capsule
    std::unique_ptr<CapsuleFile> capsule;


    //
    // Initializing
    //

  public:

    explicit VirtualMachine(std::unique_ptr<CapsuleFile> capsuleFile) : capsule(std::move(capsuleFile)) { }

    // Virtual machine factory
    static std::unique_ptr<VirtualMachine> make(const std::filesystem::path &path);


    //
    // Accessing the capsule
    //

  public:

    Manifest &getManifest() const { return capsule->getManifest(); }

    // Re-reads the manifest (and already-extracted assets) from disk,
    // discarding whatever is currently held in memory. Used when another
    // process (e.g. a running SiC64 instance) has modified the capsule.
    // The machine's UUID is deliberately preserved across this -- see the
    // implementation.
    void reload();

    const std::filesystem::path &getSourcePath() const { return capsule->getSourcePath(); }
    const std::filesystem::path &root() const { return capsule->root(); }

    bool isPreinstalled() const { return getManifest().isPreinstalled(); }
    bool isReadOnly() const { return capsule->isReadOnly(); }
    bool isOutdated() const { return capsule->isOutdated(); }

    void persist() const;
    void rename(const std::string &name);

    //
    // Managing snapshots
    //

    // Looks up a snapshot
    SnapshotInfo *lookupSnapshot(utl::UUID uuid);
    SnapshotInfo *lookupLatestSnapshot();

    // Changes the logical name of a snapshots
    void renameSnapshot(utl::UUID uuid, const std::string &name);

    // Deletes a snapshot
    bool deleteSnapshot(utl::UUID uuid);
    bool deleteSnapshot(const SnapshotInfo *info);
};