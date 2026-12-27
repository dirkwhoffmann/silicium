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
#include "RVMFile.h"
#include <QObject>
#include <QStringList>

using retro::vault::RVMFile;

class OnboardingController : public Controller {

    Q_OBJECT

    // Navigation
    QString m_page = "welcome";

    // Configuration
    QString m_platform = "c64";
    QString m_name; // As entered by the user. Empty if the suggestion is used.
    QString m_modelC64 = "c64";
    QString m_romC64 = "native";
    QString m_modelAmiga = "a500";
    QString m_romAmiga = "native";
    QString m_modelAtari = "auto";

    QStringList m_pageList;

  public:

    // Navigation
    Q_PROPERTY(int pageCount READ pageCount NOTIFY pageChanged)
    Q_PROPERTY(QString page READ page WRITE setPage NOTIFY pageChanged)
    Q_PROPERTY(int index READ index WRITE setIndex NOTIFY pageChanged)
    Q_PROPERTY(bool hasPrevPage READ hasPrevPage NOTIFY pageChanged)
    Q_PROPERTY(bool hasNextPage READ hasNextPage NOTIFY pageChanged)

    // Configuration
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY nameChanged)
    Q_PROPERTY(QString platform READ platform WRITE setPlatform NOTIFY platformChanged)
    Q_PROPERTY(QUrl platformIcon READ platformIcon NOTIFY platformChanged)
    Q_PROPERTY(QString modelC64 READ modelC64 WRITE setModelC64 NOTIFY modelC64Changed)
    Q_PROPERTY(QString romC64 READ romC64 WRITE setRomC64 NOTIFY romC64Changed)
    Q_PROPERTY(QString modelAmiga READ modelAmiga WRITE setModelAmiga NOTIFY modelAmigaChanged)
    Q_PROPERTY(QString romAmiga READ romAmiga WRITE setRomAmiga NOTIFY romAmigaChanged)
    Q_PROPERTY(QString modelAtari READ modelAtari WRITE setModelAtari NOTIFY modelAtariChanged)

    // Availability of the original Roms (rom value "native") in the Rom libraries
    Q_PROPERTY(bool hasNativeRomAmiga READ hasNativeRomAmiga NOTIFY nativeRomsChanged)
    Q_PROPERTY(QString nativeRomAmigaName READ nativeRomAmigaName NOTIFY nativeRomsChanged)
    Q_PROPERTY(bool hasNativeRomsC64 READ hasNativeRomsC64 NOTIFY nativeRomsChanged)

public:

    // Functions
    Q_INVOKABLE QString nextPage() const;
    Q_INVOKABLE QString prevPage() const;
    Q_INVOKABLE void next();
    Q_INVOKABLE void prev();

    /* Suggests a name for the new machine: the name of the chosen model, with
     * a number appended if the name is already taken ("C64", "C64-2", ...)
     */
    Q_INVOKABLE QString suggestedName() const;

    // Rescans the Rom libraries the original Roms are taken from
    Q_INVOKABLE void scanRoms();

    /* Creates a new virtual machine in the default folder (see QuickStart).
     * Returns the location of the new machine, or an empty URL on error.
     */
    Q_INVOKABLE QUrl create();

  public:

    explicit OnboardingController(QObject *parent = nullptr);
    static OnboardingController *instance();

    QString page() const { return m_page; }
    void setPage(const QString &value);

    int index() const;
    void setIndex(int value);

    int pageCount() const { return int(m_pageList.count()); }

    bool hasNextPage() const;
    bool hasPrevPage() const;
    QUrl platformIcon() const;

    // The name entered by the user, or the suggested name if there is none
    QString name() const { return m_name.trimmed().isEmpty() ? suggestedName() : m_name.trimmed(); }
    void setName(const QString &value);

    QString platform() const { return m_platform; }
    void setPlatform(const QString &value);

    QString modelC64() const { return m_modelC64; }
    void setModelC64(const QString &value);

    QString modelAmiga() const { return m_modelAmiga; }
    void setModelAmiga(const QString &value);

    // The TV standard of the console, or "auto" to match the game
    QString modelAtari() const { return m_modelAtari; }
    void setModelAtari(const QString &value);

    // The Roms to use. "native" is chosen only while the original Roms are available.
    QString romC64() const;
    void setRomC64(const QString &value);

    QString romAmiga() const;
    void setRomAmiga(const QString &value);

    bool hasNativeRomAmiga() const;
    QString nativeRomAmigaName() const;
    bool hasNativeRomsC64() const;

  signals:
    void pageChanged();
    void pageCountChanged();
    void indexChanged();

    void nameChanged();
    void platformChanged();
    void modelC64Changed();
    void romC64Changed();
    void modelAmigaChanged();
    void romAmigaChanged();
    void modelAtariChanged();
    void nativeRomsChanged();

  private:

    void buildPageList();

    // Returns the display name of the chosen model
    QString modelName() const;

    // Informs the UI that the availability of the original Roms may have changed
    void romsMayHaveChanged();
};