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
#include "Tiara.h"
#include <QColor>
#include <QList>
#include <QStringList>
#include <QUrl>
#include <QVariantMap>
#include <QVariantList>

class Si2600Controller;

/* Connects the configuration options of the core with the user interface. The
 * core holds the settings. A request that fails is reported by Si2600Controller.
 */
class Si2600ConfigController : public Controller {

    Q_OBJECT

    Si2600Controller *parent = nullptr;

  public:

    explicit Si2600ConfigController(Si2600Controller *parent = nullptr);


    //
    // Summary
    //

public:

    /* Describes the current configuration for the Summary panel:
     *
     *      features : Machine properties, each a map of 'text' and 'warning'
     *       monitor : Monitor settings
     *       profile : Profile settings
     *      revision : TIA revision
     *           pal : True if the machine runs at 50 Hz
     * monitorPreset : Matching MonitorPreset or -1
     * profilePreset : Matching ProfilePreset or -1
     */
    Q_PROPERTY(QVariantMap summary READ summary NOTIFY summaryChanged)

    QVariantMap summary() const;

    // Switches between NTSC (60 Hz) and PAL (50 Hz)
    Q_INVOKABLE void toggleVideoFormat();

    Q_INVOKABLE void setupConsole(int revision);

    /* The console the machine is set up as: 0 = automatic (the TV standard is
     * detected from the game), 1 = NTSC, 2 = PAL, 3 = SECAM, -1 = other
     */
    Q_PROPERTY(int model READ model NOTIFY summaryChanged)
    int model() const;
    void setupModel(int model);

    Q_INVOKABLE void setupMonitor(int monitor);
    Q_INVOKABLE void setupProfile(int profile);

    // Sets up an NTSC console with the default monitor and profile
    Q_INVOKABLE void setupStandardConfig();

signals:

    void summaryChanged();


    //

  public:

    // The attached cartridge. The details come from the cartridge database
    Q_PROPERTY(bool hasCartridge READ hasCartridge NOTIFY romConfigChanged)
    Q_PROPERTY(QString cartTitle READ cartTitle NOTIFY romConfigChanged)
    Q_PROPERTY(QString cartVendor READ cartVendor NOTIFY romConfigChanged)
    Q_PROPERTY(QString cartNumber READ cartNumber NOTIFY romConfigChanged)
    Q_PROPERTY(QString cartType READ cartType NOTIFY romConfigChanged)

    // Titles of the cartridges in the user's library. Attach one by passing its
    // index to installCartridge()
    Q_PROPERTY(QStringList availableCartridges READ availableCartridges NOTIFY romConfigChanged)

    bool hasCartridge() const;
    QString cartTitle() const;
    QString cartVendor() const;
    QString cartNumber() const;
    QString cartType() const;
    QStringList availableCartridges() const;

    // Checks if a file looks like a cartridge
    Q_INVOKABLE bool isCartridge(const QUrl &url) const;

    // Attaches a cartridge. If it is known, it is added to the library
    Q_INVOKABLE void loadCartridge(const QUrl &url);
    Q_INVOKABLE void installCartridge(int index);
    Q_INVOKABLE void installTestCartridge();
    Q_INVOKABLE void deleteCartridge();

  private:

    void copyToLibrary(const std::filesystem::path &path);


    //
    // Hardware
    //

  public:

    Q_PROPERTY(int TIA_REVISION READ tiaRevision WRITE setTiaRevision NOTIFY configChanged)
    Q_PROPERTY(bool TIA_AUTO_DETECT READ tiaAutoDetect WRITE setTiaAutoDetect NOTIFY configChanged)
    Q_PROPERTY(int MEM_INIT_PATTERN READ ramPattern WRITE setRamPattern NOTIFY configChanged)

    int tiaRevision() const { return (int)get(tiara::Opt::TIA_REVISION); }
    void setTiaRevision(int value) { set(tiara::Opt::TIA_REVISION, (i64)value); }
    bool tiaAutoDetect() const { return (bool)get(tiara::Opt::TIA_AUTO_DETECT); }
    void setTiaAutoDetect(bool value) { set(tiara::Opt::TIA_AUTO_DETECT, (i64)value); }
    int ramPattern() const { return (int)get(tiara::Opt::MEM_INIT_PATTERN); }
    void setRamPattern(int value) { set(tiara::Opt::MEM_INIT_PATTERN, (i64)value); }

    // The colors of the current palette (128 entries, laid out in 16 rows of 8)
    Q_PROPERTY(QVariantList colorPalette READ colorPalette NOTIFY configChanged)

    // Properties of the selected TV standard
    Q_PROPERTY(int fps READ fps NOTIFY configChanged)
    Q_PROPERTY(double cpuFrequency READ cpuFrequency NOTIFY configChanged)
    Q_PROPERTY(int scanlines READ scanlines NOTIFY configChanged)
    Q_PROPERTY(int uniqueColors READ uniqueColors NOTIFY configChanged)

    QVariantList colorPalette() const;
    int fps() const;
    double cpuFrequency() const;
    int scanlines() const;
    int uniqueColors() const;

    Q_INVOKABLE void restoreHardwareDefaults();


    //
    // Controllers
    //

  public:

    Q_PROPERTY(int PORT_DEVICE0 READ device0 WRITE setDevice0 NOTIFY configChanged)
    Q_PROPERTY(int PORT_DEVICE1 READ device1 WRITE setDevice1 NOTIFY configChanged)
    Q_PROPERTY(bool PORT_AUTO_DETECT0 READ deviceAutoDetect0 WRITE setDeviceAutoDetect0 NOTIFY configChanged)
    Q_PROPERTY(bool PORT_AUTO_DETECT1 READ deviceAutoDetect1 WRITE setDeviceAutoDetect1 NOTIFY configChanged)
    Q_PROPERTY(bool AUTOFIRE READ autofire WRITE setAutofire NOTIFY configChanged)
    Q_PROPERTY(bool AUTOFIRE_BURSTS READ autofireBursts WRITE setAutofireBursts NOTIFY configChanged)
    Q_PROPERTY(int AUTOFIRE_BULLETS READ autofireBullets WRITE setAutofireBullets NOTIFY configChanged)
    Q_PROPERTY(int AUTOFIRE_DELAY READ autofireDelay WRITE setAutofireDelay NOTIFY configChanged)

    int device0() const { return (int)get(tiara::Opt::PORT_DEVICE, 0); }
    void setDevice0(int value) { set(tiara::Opt::PORT_DEVICE, (i64)value, 0); }
    int device1() const { return (int)get(tiara::Opt::PORT_DEVICE, 1); }
    void setDevice1(int value) { set(tiara::Opt::PORT_DEVICE, (i64)value, 1); }
    bool deviceAutoDetect0() const { return (bool)get(tiara::Opt::PORT_AUTO_DETECT, 0); }
    void setDeviceAutoDetect0(bool value) { set(tiara::Opt::PORT_AUTO_DETECT, (i64)value, 0); }
    bool deviceAutoDetect1() const { return (bool)get(tiara::Opt::PORT_AUTO_DETECT, 1); }
    void setDeviceAutoDetect1(bool value) { set(tiara::Opt::PORT_AUTO_DETECT, (i64)value, 1); }
    bool autofire() const { return (bool)get(tiara::Opt::AUTOFIRE); }
    void setAutofire(bool value) { set(tiara::Opt::AUTOFIRE, (i64)value); }
    bool autofireBursts() const { return (bool)get(tiara::Opt::AUTOFIRE_BURSTS); }
    void setAutofireBursts(bool value) { set(tiara::Opt::AUTOFIRE_BURSTS, (i64)value); }
    int autofireBullets() const { return (int)get(tiara::Opt::AUTOFIRE_BULLETS); }
    void setAutofireBullets(int value) { set(tiara::Opt::AUTOFIRE_BULLETS, (i64)value); }
    int autofireDelay() const { return (int)get(tiara::Opt::AUTOFIRE_DELAY); }
    void setAutofireDelay(int value) { set(tiara::Opt::AUTOFIRE_DELAY, (i64)value); }

    Q_INVOKABLE void restoreControllersDefaults();


    //
    // Performance
    //

  public:

    Q_PROPERTY(int ATARI_WARP_MODE READ warpMode WRITE setWarpMode NOTIFY configChanged)
    Q_PROPERTY(bool ATARI_VSYNC READ vsync WRITE setVsync NOTIFY configChanged)
    Q_PROPERTY(int ATARI_SPEED_BOOST READ speedBoost WRITE setSpeedBoost NOTIFY configChanged)
    Q_PROPERTY(int ATARI_RUN_AHEAD READ runAhead WRITE setRunAhead NOTIFY configChanged)
    Q_PROPERTY(int maxRunAhead READ maxRunAhead CONSTANT)
    Q_PROPERTY(int maxRunBehind READ maxRunBehind CONSTANT)

    int warpMode() const { return (int)get(tiara::Opt::ATARI_WARP_MODE); }
    void setWarpMode(int value) { set(tiara::Opt::ATARI_WARP_MODE, (i64)value); }
    bool vsync() const { return (bool)get(tiara::Opt::ATARI_VSYNC); }
    void setVsync(bool value) { set(tiara::Opt::ATARI_VSYNC, (i64)value); }
    int speedBoost() const { return (int)get(tiara::Opt::ATARI_SPEED_BOOST); }
    void setSpeedBoost(int value) { set(tiara::Opt::ATARI_SPEED_BOOST, (i64)value); }
    int runAhead() const { return (int)get(tiara::Opt::ATARI_RUN_AHEAD); }
    void setRunAhead(int value) { set(tiara::Opt::ATARI_RUN_AHEAD, (i64)value); }
    int maxRunAhead() const;
    int maxRunBehind() const;

    // Enabled collision checks (one bit per pair, see TIA::collisionTable)
    Q_PROPERTY(int TIA_COLLISIONS READ collisions NOTIFY configChanged)

    int collisions() const { return (int)get(tiara::Opt::TIA_COLLISIONS); }
    Q_INVOKABLE void setCollision(int bit, bool value);

    Q_INVOKABLE void restorePerformanceDefaults();


    //
    // Audio
    //

  public:

    Q_PROPERTY(int AUD_VOL0 READ vol0 WRITE setVol0 NOTIFY configChanged)
    Q_PROPERTY(int AUD_VOL1 READ vol1 WRITE setVol1 NOTIFY configChanged)
    Q_PROPERTY(int AUD_PAN0 READ pan0 WRITE setPan0 NOTIFY configChanged)
    Q_PROPERTY(int AUD_PAN1 READ pan1 WRITE setPan1 NOTIFY configChanged)
    Q_PROPERTY(int AUD_VOL_L READ volL WRITE setVolL NOTIFY configChanged)
    Q_PROPERTY(int AUD_VOL_R READ volR WRITE setVolR NOTIFY configChanged)
    Q_PROPERTY(bool AUD_ASR READ asr WRITE setAsr NOTIFY configChanged)

    int vol0() const { return (int)get(tiara::Opt::AUD_VOL0); }
    void setVol0(int value) { set(tiara::Opt::AUD_VOL0, (i64)value); }
    int vol1() const { return (int)get(tiara::Opt::AUD_VOL1); }
    void setVol1(int value) { set(tiara::Opt::AUD_VOL1, (i64)value); }
    int pan0() const { return (int)get(tiara::Opt::AUD_PAN0); }
    void setPan0(int value) { set(tiara::Opt::AUD_PAN0, (i64)value); }
    int pan1() const { return (int)get(tiara::Opt::AUD_PAN1); }
    void setPan1(int value) { set(tiara::Opt::AUD_PAN1, (i64)value); }
    int volL() const { return (int)get(tiara::Opt::AUD_VOL_L); }
    void setVolL(int value) { set(tiara::Opt::AUD_VOL_L, (i64)value); }
    int volR() const { return (int)get(tiara::Opt::AUD_VOL_R); }
    void setVolR(int value) { set(tiara::Opt::AUD_VOL_R, (i64)value); }
    bool asr() const { return (bool)get(tiara::Opt::AUD_ASR); }
    void setAsr(bool value) { set(tiara::Opt::AUD_ASR, (i64)value); }

    Q_PROPERTY(int AUD_SAMPLING READ sampling WRITE setSampling NOTIFY configChanged)

    int sampling() const { return (int)get(tiara::Opt::AUD_SAMPLING); }
    void setSampling(int value) { set(tiara::Opt::AUD_SAMPLING, (i64)value); }

    Q_PROPERTY(int AUD_BUFFER_SIZE READ audioBufferSize WRITE setAudioBufferSize NOTIFY configChanged)

    int audioBufferSize() const { return (int)get(tiara::Opt::AUD_BUFFER_SIZE); }
    void setAudioBufferSize(int value) { set(tiara::Opt::AUD_BUFFER_SIZE, (i64)value); }

    Q_INVOKABLE void restoreAudioDefaults();


    //
    // Video
    //

  public:

    Q_PROPERTY(int MON_PALETTE READ palette WRITE setPalette NOTIFY configChanged)
    Q_PROPERTY(int MON_BRIGHTNESS READ brightness WRITE setBrightness NOTIFY configChanged)
    Q_PROPERTY(int MON_CONTRAST READ contrast WRITE setContrast NOTIFY configChanged)
    Q_PROPERTY(int MON_SATURATION READ saturation WRITE setSaturation NOTIFY configChanged)
    Q_PROPERTY(int MON_HCENTER READ hCenter WRITE setHCenter NOTIFY configChanged)
    Q_PROPERTY(int MON_VCENTER READ vCenter WRITE setVCenter NOTIFY configChanged)
    Q_PROPERTY(int MON_HZOOM READ hZoom WRITE setHZoom NOTIFY configChanged)
    Q_PROPERTY(int MON_VZOOM READ vZoom WRITE setVZoom NOTIFY configChanged)
    Q_PROPERTY(bool VID_WHITE_NOISE READ whiteNoise WRITE setWhiteNoise NOTIFY configChanged)

    int palette() const { return (int)get(tiara::Opt::MON_PALETTE); }
    void setPalette(int value) { set(tiara::Opt::MON_PALETTE, (i64)value); }
    int brightness() const { return (int)get(tiara::Opt::MON_BRIGHTNESS); }
    void setBrightness(int value) { set(tiara::Opt::MON_BRIGHTNESS, (i64)value); }
    int contrast() const { return (int)get(tiara::Opt::MON_CONTRAST); }
    void setContrast(int value) { set(tiara::Opt::MON_CONTRAST, (i64)value); }
    int saturation() const { return (int)get(tiara::Opt::MON_SATURATION); }
    void setSaturation(int value) { set(tiara::Opt::MON_SATURATION, (i64)value); }
    int hCenter() const { return (int)get(tiara::Opt::MON_HCENTER); }
    void setHCenter(int value) { set(tiara::Opt::MON_HCENTER, (i64)value); }
    int vCenter() const { return (int)get(tiara::Opt::MON_VCENTER); }
    void setVCenter(int value) { set(tiara::Opt::MON_VCENTER, (i64)value); }
    int hZoom() const { return (int)get(tiara::Opt::MON_HZOOM); }
    void setHZoom(int value) { set(tiara::Opt::MON_HZOOM, (i64)value); }
    int vZoom() const { return (int)get(tiara::Opt::MON_VZOOM); }
    void setVZoom(int value) { set(tiara::Opt::MON_VZOOM, (i64)value); }
    bool whiteNoise() const { return (bool)get(tiara::Opt::VID_WHITE_NOISE); }
    void setWhiteNoise(bool value) { set(tiara::Opt::VID_WHITE_NOISE, (i64)value); }

    Q_INVOKABLE void restoreVideoDefaults();


    //
    // X-Ray
    //

  public:

    Q_PROPERTY(int XRAY_MODE READ xrayMode WRITE setXrayMode NOTIFY configChanged)
    Q_PROPERTY(bool XRAY_OVERLAY READ xrayOverlay WRITE setXrayOverlay NOTIFY configChanged)
    Q_PROPERTY(int XRAY_OVERLAY_STYLE READ xrayOverlayStyle WRITE setXrayOverlayStyle NOTIFY configChanged)
    Q_PROPERTY(int XRAY_OVERLAY_OPACITY READ xrayOpacity WRITE setXrayOpacity NOTIFY configChanged)
    Q_PROPERTY(int XRAY_COMPOSITOR READ xrayCompositor WRITE setXrayCompositor NOTIFY configChanged)
    Q_PROPERTY(int XRAY_CUT_LAYERS READ xrayCutLayers NOTIFY configChanged)

    // XRAY_CHANNEL0 - XRAY_CHANNEL8 and XRAY_COLOR0 - XRAY_COLOR8
    Q_PROPERTY(QList<bool> xrayChannels READ xrayChannels NOTIFY configChanged)
    Q_PROPERTY(QList<QColor> xrayColors READ xrayColors NOTIFY configChanged)

    int xrayMode() const { return (int)get(tiara::Opt::XRAY_MODE); }
    void setXrayMode(int value) { set(tiara::Opt::XRAY_MODE, (i64)value); }
    bool xrayOverlay() const { return (bool)get(tiara::Opt::XRAY_OVERLAY); }
    void setXrayOverlay(bool value) { set(tiara::Opt::XRAY_OVERLAY, (i64)value); }
    int xrayOverlayStyle() const { return (int)get(tiara::Opt::XRAY_OVERLAY_STYLE); }
    void setXrayOverlayStyle(int value) { set(tiara::Opt::XRAY_OVERLAY_STYLE, (i64)value); }
    int xrayOpacity() const { return (int)get(tiara::Opt::XRAY_OVERLAY_OPACITY); }
    void setXrayOpacity(int value) { set(tiara::Opt::XRAY_OVERLAY_OPACITY, (i64)value); }
    int xrayCompositor() const { return (int)get(tiara::Opt::XRAY_COMPOSITOR); }
    void setXrayCompositor(int value) { set(tiara::Opt::XRAY_COMPOSITOR, (i64)value); }
    int xrayCutLayers() const { return (int)get(tiara::Opt::XRAY_CUT_LAYERS); }
    QList<bool> xrayChannels() const;
    QList<QColor> xrayColors() const;

    Q_INVOKABLE void enableXrayChannel(int nr, bool value);
    Q_INVOKABLE void cutXrayLayer(int nr, bool value);
    Q_INVOKABLE void setXrayColor(int nr, const QColor &color);


    //
    // Logic analyzer (see Si2600LogicAnalyzerController for the probes)
    //

  public:

    Q_PROPERTY(bool LA_CONNECT READ laConnect WRITE setLaConnect NOTIFY configChanged)

    bool laConnect() const { return (bool)get(tiara::Opt::LA_CONNECT); }
    void setLaConnect(bool value) { set(tiara::Opt::LA_CONNECT, (i64)value); }


    //
    // Servers
    //

  public:

    Q_PROPERTY(bool SRV_RSH_ENABLE READ rshServerEnable WRITE setRshServerEnable NOTIFY configChanged)
    Q_PROPERTY(int SRV_RSH_TRANSPORT READ rshServerTransport WRITE setRshServerTransport NOTIFY configChanged)
    Q_PROPERTY(int SRV_RSH_PORT READ rshServerPort WRITE setRshServerPort NOTIFY configChanged)
    Q_PROPERTY(bool SRV_RPC_ENABLE READ rpcServerEnable WRITE setRpcServerEnable NOTIFY configChanged)
    Q_PROPERTY(int SRV_RPC_TRANSPORT READ rpcServerTransport WRITE setRpcServerTransport NOTIFY configChanged)
    Q_PROPERTY(int SRV_RPC_PORT READ rpcServerPort WRITE setRpcServerPort NOTIFY configChanged)
    Q_PROPERTY(bool SRV_PROM_ENABLE READ promServerEnable WRITE setPromServerEnable NOTIFY configChanged)
    Q_PROPERTY(int SRV_PROM_TRANSPORT READ promServerTransport WRITE setPromServerTransport NOTIFY configChanged)
    Q_PROPERTY(int SRV_PROM_PORT READ promServerPort WRITE setPromServerPort NOTIFY configChanged)
    Q_PROPERTY(bool SRV_MCP_ENABLE READ mcpServerEnable WRITE setMcpServerEnable NOTIFY configChanged)
    Q_PROPERTY(int SRV_MCP_TRANSPORT READ mcpServerTransport WRITE setMcpServerTransport NOTIFY configChanged)
    Q_PROPERTY(int SRV_MCP_PORT READ mcpServerPort WRITE setMcpServerPort NOTIFY configChanged)

    bool rshServerEnable() const { return (bool)get(tiara::Opt::SRV_ENABLE, isize(tiara::ServerType::RSH)); }
    void setRshServerEnable(bool value) { set(tiara::Opt::SRV_ENABLE, (i64)value, isize(tiara::ServerType::RSH)); }
    int rshServerTransport() const { return (int)get(tiara::Opt::SRV_TRANSPORT, isize(tiara::ServerType::RSH)); }
    void setRshServerTransport(int value) { set(tiara::Opt::SRV_TRANSPORT, (i64)value, isize(tiara::ServerType::RSH)); }
    int rshServerPort() const { return (int)get(tiara::Opt::SRV_PORT, isize(tiara::ServerType::RSH)); }
    void setRshServerPort(int value) { set(tiara::Opt::SRV_PORT, (i64)value, isize(tiara::ServerType::RSH)); }
    bool rpcServerEnable() const { return (bool)get(tiara::Opt::SRV_ENABLE, isize(tiara::ServerType::RPC)); }
    void setRpcServerEnable(bool value) { set(tiara::Opt::SRV_ENABLE, (i64)value, isize(tiara::ServerType::RPC)); }
    int rpcServerTransport() const { return (int)get(tiara::Opt::SRV_TRANSPORT, isize(tiara::ServerType::RPC)); }
    void setRpcServerTransport(int value) { set(tiara::Opt::SRV_TRANSPORT, (i64)value, isize(tiara::ServerType::RPC)); }
    int rpcServerPort() const { return (int)get(tiara::Opt::SRV_PORT, isize(tiara::ServerType::RPC)); }
    void setRpcServerPort(int value) { set(tiara::Opt::SRV_PORT, (i64)value, isize(tiara::ServerType::RPC)); }
    bool promServerEnable() const { return (bool)get(tiara::Opt::SRV_ENABLE, isize(tiara::ServerType::PROM)); }
    void setPromServerEnable(bool value) { set(tiara::Opt::SRV_ENABLE, (i64)value, isize(tiara::ServerType::PROM)); }
    int promServerTransport() const { return (int)get(tiara::Opt::SRV_TRANSPORT, isize(tiara::ServerType::PROM)); }
    void setPromServerTransport(int value) { set(tiara::Opt::SRV_TRANSPORT, (i64)value, isize(tiara::ServerType::PROM)); }
    int promServerPort() const { return (int)get(tiara::Opt::SRV_PORT, isize(tiara::ServerType::PROM)); }
    void setPromServerPort(int value) { set(tiara::Opt::SRV_PORT, (i64)value, isize(tiara::ServerType::PROM)); }
    bool mcpServerEnable() const { return (bool)get(tiara::Opt::SRV_ENABLE, isize(tiara::ServerType::MCP)); }
    void setMcpServerEnable(bool value) { set(tiara::Opt::SRV_ENABLE, (i64)value, isize(tiara::ServerType::MCP)); }
    int mcpServerTransport() const { return (int)get(tiara::Opt::SRV_TRANSPORT, isize(tiara::ServerType::MCP)); }
    void setMcpServerTransport(int value) { set(tiara::Opt::SRV_TRANSPORT, (i64)value, isize(tiara::ServerType::MCP)); }
    int mcpServerPort() const { return (int)get(tiara::Opt::SRV_PORT, isize(tiara::ServerType::MCP)); }
    void setMcpServerPort(int value) { set(tiara::Opt::SRV_PORT, (i64)value, isize(tiara::ServerType::MCP)); }

    // Restores the factory settings of all options the Server panel shows
    Q_INVOKABLE void restoreServerDefaults();


    //
    // Helpers
    //

  private:

    i64 get(tiara::Opt opt, isize id = 0) const;

    // Changes an option of all components or of a single one
    void set(tiara::Opt opt, i64 value);
    void set(tiara::Opt opt, i64 value, isize id);

    void restoreDefaults(std::initializer_list<tiara::Opt> options);

  signals:

    void configChanged();
    void romConfigChanged();
};
