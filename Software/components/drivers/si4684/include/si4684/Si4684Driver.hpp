/**
 * @file    Si4684Driver.hpp
 * @brief   Si4684 DAB+/FM tuner — boot, tuning, status, and service control.
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 *
 * Copyright 2026 Michele Bigi
 * SPDX-License-Identifier: Apache-2.0
 *
 * @author  Michele Bigi
 * @date    2026-07-06
 */
#pragma once

#include "core/FrequencyKHz.hpp"
#include "core/IFirmwareBlobReader.hpp"
#include "core/SeekDirection.hpp"
#include "si4684/Si4684Band.hpp"
#include "si4684/Si4684Error.hpp"
#include "si4684/Si4684Types.hpp"

#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace si4684 {

/**
 * @brief    Si4684Pins — board GPIO/SPI identifiers for the tuner.
 *
 * @dname    Si4684Pins
 * @return   n/a (type)
 * @pubstate Immutable wiring snapshot from board_pins.hpp.
 *
 * @author   Michele Bigi
 * @date     2026-07-06
 */
struct Si4684Pins {
    int spiHost;  ///< ESP32 SPI host peripheral index.
    int csGpio;   ///< Chip-select GPIO.
    int misoGpio; ///< MISO GPIO.
    int mosiGpio; ///< MOSI GPIO.
    int sclkGpio; ///< SCLK GPIO.
    int rstbGpio; ///< RESET# GPIO (active low).
    int intbGpio; ///< INTB GPIO (optional status interrupt).
    bool sharedBus = false; ///< Bus already initialised by the caller.
};

/**
 * @brief    Si4684NvLayout — where the images sit on the NVSPI flash.
 *
 * @dname    Si4684NvLayout
 * @return   n/a (type)
 * @pubstate Plain byte offsets; AN649 FLASH_LOAD needs contiguous images.
 *
 * @author   Michele Bigi
 * @date     2026-10-31
 */
struct Si4684NvLayout {
    std::uint32_t dabOffset; ///< First byte of the DAB image.
    std::uint32_t fmOffset;  ///< First byte of the FM image.
};

/**
 * @brief    Si4684Driver — full Si4684 control over SPI (AN649 / PE5PVB).
 *
 * @dname    Si4684Driver
 * @return   n/a (type)
 * @pubstate Owns the SPI link and boot state. Register-level command bytes
 *           stay private; callers use intent-level methods only.
 *
 * Implements the documented boot sequence plus band-specific tuning, property
 * access, RSQ/DIGRAD reads, and DAB service selection.
 *
 * @author   Michele Bigi
 * @date     2026-07-06
 */
class Si4684Driver {
public:
    /**
     * @brief    Si4684Driver — construct with board pins and firmware blobs.
     *
     * @dname    Si4684Driver
     * @param    pins      Board SPI and GPIO wiring.
     * @param    patch     ROM patch blob reader for HOST_LOAD.
     * @param    dabImage  DAB application image reader.
     * @param    fmImage   FM application image reader.
     * @pubstate stores pin map and blob references; not booted until boot().
     *
     * @author   Michele Bigi
     * @date     2026-07-06
     */
    Si4684Driver(Si4684Pins pins,
                 const core::IFirmwareBlobReader& patch,
                 const core::IFirmwareBlobReader& dabImage,
                 const core::IFirmwareBlobReader& fmImage);

    /**
     * @brief    ~Si4684Driver — release SPI resources.
     *
     * @dname    ~Si4684Driver
     * @pubstate removes SPI device and bus when active.
     *
     * @author   Michele Bigi
     * @date     2026-07-06
     */
    ~Si4684Driver();

    Si4684Driver(const Si4684Driver&) = delete;
    Si4684Driver& operator=(const Si4684Driver&) = delete;

    /**
     * @brief    syncNvFlash — make the NVSPI flash hold the current images.
     *
     * @dname    syncNvFlash
     * @param    layout     Where the images belong on the flash.
     * @param    xtalIbias  As for boot().
     * @param    xtalCtun   As for boot().
     * @param    xtalFreqHz As for boot().
     * @return   true when the flash had to be written, false when it already
     *           matched, or Si4684Error.
     * @pubstate leaves the chip patched but not booted; boot() resets it.
     *           Checks with FLASH_CHECK_CRC32 and writes with
     *           FLASH_WRITE_BLOCK_READBACK_VERIFY (AN649 §6.5.1.1).
     *
     * @author   Michele Bigi
     * @date     2026-10-31
     */
    /**
     * @brief    probeNvFlash — read-only diagnosis of the NVSPI flash (U7).
     *
     * @details  Patches the bootloader as syncNvFlash() does, then sends only
     *           FLASH_GET_PROPERTY (0x05 0x11) and FLASH_CHECK_CRC32
     *           (0x05 0x02). Never erases or writes. For each check it reads
     *           STATUS0-3 and RESP4-5 (the error code after ERR_CMD) and the
     *           time the chip took. CRC candidates: every known CRC32 flavour
     *           of all-0xFF (erased) and all-0x00 (MISO stuck low) contents.
     *           nvClockKHz != 0 first sets SPI_CLOCK_FREQ_KHZ with
     *           FLASH_SET_PROPERTY_LIST (0x05 0x10): volatile, chip RAM only.
     * @return   Human-readable log; leaves the chip in reset.
     */
    [[nodiscard]] std::string probeNvFlash(std::uint8_t xtalIbias,
                                           std::uint8_t xtalCtun,
                                           std::uint32_t xtalFreqHz,
                                           std::uint16_t nvClockKHz);

    /**
     * @brief    holdPatched — patch the bootloader, then stay out of reset.
     *
     * @details  For a meter on U7 while the chip drives its NVSPI pins idle
     *           (SPI mode 3: NVSSB and NVSCLK high). Sends no flash
     *           subcommand. Puts the chip back in reset after holdMs.
     * @return   Human-readable log.
     */
    [[nodiscard]] std::string holdPatched(std::uint8_t xtalIbias,
                                          std::uint8_t xtalCtun,
                                          std::uint32_t xtalFreqHz,
                                          std::uint32_t holdMs);

    [[nodiscard]] std::expected<bool, Si4684Error> syncNvFlash(
        Si4684NvLayout layout, std::uint8_t xtalIbias, std::uint8_t xtalCtun,
        std::uint32_t xtalFreqHz);

    /**
     * @brief    bootFromNvFlash — load images with FLASH_LOAD from now on.
     *
     * @dname    bootFromNvFlash
     * @param    layout  Offsets verified by syncNvFlash().
     * @pubstate later boot() calls stop streaming images over HOST_LOAD; the
     *           patch still comes from the host (AN649 §5.8).
     *
     * @author   Michele Bigi
     * @date     2026-10-31
     */
    void bootFromNvFlash(Si4684NvLayout layout) noexcept;

    /**
     * @brief    boot — cold-start: pulse RSTB#, load patch/image, configure I/O.
     *
     * @details  Pulses RSTB# (active-low reset): gpio_config enables the ESP32
     *           internal pull-down while switching GPIO38 to output so the net
     *           cannot glitch high before gpio_set_level(0). That guards the
     *           Si4684 datasheet rule that RSTB must stay low until supplies are
     *           stable; the board's external pull-down already holds RSTB during
     *           rail ramp before app_main runs.
     *
     * @dname    boot
     * @param    band       DAB or FM application to load.
     * @param    xtalIbias  POWER_UP ARG3 IBIAS, 10 uA steps (AN649 §Command
     *                      0x01); default matches the values already
     *                      verified live (72 = 720 uA startup bias).
     * @param    xtalCtun   POWER_UP ARG8 CTUN, 0-63 (AN649 §Command 0x01);
     *                      default matches the values already verified live.
     * @param    xtalFreqHz POWER_UP ARG4-7 XTAL_FREQ in Hz (AN649 §Command
     *                      0x01); default 19,200,000 (nominal crystal
     *                      frequency). Deliberately overriding this away
     *                      from the crystal's true nominal value is a valid
     *                      software calibration trick: it tells the chip's
     *                      internal PLL math "the crystal actually runs at
     *                      this rate," compensating any real physical
     *                      offset (from load-cap mismatch etc) without
     *                      touching CTUN. See FM_RSQ_STATUS FREQOFF for the
     *                      measurement this is meant to null out.
     * @return   Ok on success, or Si4684Error.
     * @pubstate writes booted_ and loadedBand_ on success.
     *
     * @author   Michele Bigi
     * @date     2026-07-06
     */
    [[nodiscard]] std::expected<void, Si4684Error> boot(
        Si4684Band band, std::uint8_t xtalIbias = 72U,
        std::uint8_t xtalCtun = 31U, std::uint32_t xtalFreqHz = 19200000U);

    /**
     * @brief    recalibrateXtal — re-run boot() with new crystal parameters.
     *
     * @dname    recalibrateXtal
     * @param    xtalIbias   New POWER_UP ARG3 IBIAS.
     * @param    xtalCtun    New POWER_UP ARG8 CTUN.
     * @param    xtalFreqHz  New POWER_UP ARG4-7 XTAL_FREQ in Hz.
     * @return   Ok on success, or Si4684Error::NotBooted if never booted.
     * @pubstate forces booted_=false then re-runs boot() for the currently
     *           loaded band -- full RSTB# pulse + patch/image reload, same
     *           as a cold boot, just without an ESP32 restart. Diagnostic:
     *           lets a calibration script iterate crystal parameters live
     *           over HTTP instead of a firmware rebuild+reflash per value.
     *
     * @author   Michele Bigi
     * @date     2026-08-23
     */
    [[nodiscard]] std::expected<void, Si4684Error> recalibrateXtal(
        std::uint8_t xtalIbias, std::uint8_t xtalCtun,
        std::uint32_t xtalFreqHz);

    /**
     * @brief    isBooted — query whether boot completed successfully.
     *
     * @dname    isBooted
     * @return   true after a successful boot().
     * @pubstate reads booted_.
     *
     * @author   Michele Bigi
     * @date     2026-07-06
     */
    [[nodiscard]] bool isBooted() const noexcept;

    /**
     * @brief    loadedBand — read the active application band.
     *
     * @dname    loadedBand
     * @return   Si4684Band loaded by the last successful boot().
     * @pubstate reads loadedBand_.
     *
     * @author   Michele Bigi
     * @date     2026-07-06
     */
    [[nodiscard]] Si4684Band loadedBand() const noexcept;

    /**
     * @brief    getPartInfo — read chip identity and firmware revision.
     *
     * @dname    getPartInfo
     * @return   Si4684PartInfo on success, or Si4684Error.
     * @pubstate reads chip via GET_PART_INFO (AN649).
     *
     * @author   Michele Bigi
     * @date     2026-07-06
     */
    [[nodiscard]] std::expected<Si4684PartInfo, Si4684Error> getPartInfo();

    /**
     * @brief    getSysState — read the running application state.
     *
     * @dname    getSysState
     * @return   Si4684SysState on success, or Si4684Error.
     * @pubstate reads chip via GET_SYS_STATE.
     *
     * @author   Michele Bigi
     * @date     2026-07-06
     */
    [[nodiscard]] std::expected<Si4684SysState, Si4684Error> getSysState();

    /**
     * @brief    setProperty — write a Skyworks property (SET_PROPERTY 0x13).
     *
     * @dname    setProperty
     * @param    propertyId  16-bit property address.
     * @param    value       16-bit property value.
     * @return   Ok on success, or Si4684Error.
     * @pubstate writes property via SPI command.
     *
     * @author   Michele Bigi
     * @date     2026-07-06
     */
    [[nodiscard]] std::expected<void, Si4684Error> setProperty(
        std::uint16_t propertyId, std::uint16_t value);

    /**
     * @brief    setVolume — set audio attenuator 0–63 (property 0x0300).
     *
     * @dname    setVolume
     * @param    level  Attenuator level 0–63.
     * @return   Ok on success, or Si4684Error.
     * @pubstate writes AUDIO_VOLUME property.
     *
     * @author   Michele Bigi
     * @date     2026-07-06
     */
    [[nodiscard]] std::expected<void, Si4684Error> setVolume(std::uint8_t level);

    /**
     * @brief    tuneFm — tune FM to a validated centre frequency.
     *
     * @dname    tuneFm
     * @param    frequency  FM centre frequency in kHz.
     * @param    antCap     FM_TUNE_FREQ ARG4/5 ANTCAP (AN649 Command 0x30).
     *                      0 = automatic (varactor set from FE_VARM/VARB
     *                      properties); 1-128 bypasses auto-tune and forces
     *                      the on-chip antenna varactor directly (AN851
     *                      Appendix A calibration procedure).
     * @return   Ok on success, or Si4684Error::WrongBand / TuneFailed.
     * @pubstate sends FM_TUNE_FREQ and waits for STC (AN649).
     *
     * @author   Michele Bigi
     * @date     2026-07-06
     */
    [[nodiscard]] std::expected<void, Si4684Error> tuneFm(
        core::FrequencyKHz frequency, std::uint8_t antCap = 0U);

    /**
     * @brief    seekFm — seek FM in the given direction.
     *
     * @dname    seekFm
     * @param    direction  Up or Down scan direction.
     * @param    wrap       Band wrap behaviour for FM_SEEK_START.
     * @return   New centre frequency on success, or Si4684Error.
     * @pubstate sends FM_SEEK_START and waits for STC.
     *
     * @author   Michele Bigi
     * @date     2026-07-06
     */
    [[nodiscard]] std::expected<core::FrequencyKHz, Si4684Error> seekFm(
        core::SeekDirection direction, SeekBandWrap wrap);

    /**
     * @brief    readFmRsq — read FM signal quality metrics.
     *
     * @dname    readFmRsq
     * @return   Si4684FmRsq on success, or Si4684Error.
     * @pubstate reads FM_RSQ_STATUS response bytes.
     *
     * @author   Michele Bigi
     * @date     2026-07-06
     */
    [[nodiscard]] std::expected<Si4684FmRsq, Si4684Error> readFmRsq();

    /**
     * @brief    readFmRds — read a raw RDS group snapshot.
     *
     * @dname    readFmRds
     * @return   Si4684FmRdsStatus on success, or Si4684Error.
     * @pubstate reads FM_RDS_STATUS response bytes.
     *
     * @author   Michele Bigi
     * @date     2026-07-06
     */
    [[nodiscard]] std::expected<Si4684FmRdsStatus, Si4684Error> readFmRds();

    /**
     * @brief    readDabServiceData — read one queued DAB data-service block.
     *
     * @dname    readDabServiceData
     * @param    statusOnly  Poll queue depth without consuming payload.
     * @param    ack         Acknowledge DSRVINT when reading payload.
     * @return   Data block on success, nullopt when queue empty, or Si4684Error.
     * @pubstate reads GET_DIGITAL_SERVICE_DATA response bytes.
     *
     * @author   Michele Bigi
     * @date     2026-07-06
     */
    [[nodiscard]] std::expected<std::optional<Si4684DabServiceData>, Si4684Error>
    readDabServiceData(bool statusOnly, bool ack);

    /**
     * @brief    installDefaultDabFrequencyPlan — load Band III frequency list.
     *
     * @dname    installDefaultDabFrequencyPlan
     * @return   Ok on success, or Si4684Error.
     * @pubstate sends DAB_SET_FREQ_LIST with kDefaultDabFrequencyKhz.
     *
     * @author   Michele Bigi
     * @date     2026-07-06
     */
    [[nodiscard]] std::expected<void, Si4684Error> installDefaultDabFrequencyPlan();

    /**
     * @brief    tuneDab — tune to a Band III ensemble index.
     *
     * @dname    tuneDab
     * @param    freqIndex  Ensemble index 0–37.
     * @param    antCap     ANTCAP[7:0] override (0-128, AN649 Command 0xB0
     *                      ARG4). 0 = automatic front-end tuning; other
     *                      values force a specific varactor setting, for
     *                      antenna calibration sweeps (mirrors tuneFm).
     * @return   Ok on success, or Si4684Error.
     * @pubstate sends DAB_TUNE_FREQ and waits for STC.
     *
     * @author   Michele Bigi
     * @date     2026-07-06
     */
    [[nodiscard]] std::expected<void, Si4684Error> tuneDab(
        std::uint8_t freqIndex, std::uint8_t antCap = 0U);

    /**
     * @brief    readDabDigRadStatus — read ensemble lock metrics.
     *
     * @dname    readDabDigRadStatus
     * @return   Si4684DabDigRadStatus on success, or Si4684Error.
     * @pubstate reads DAB_DIGRAD_STATUS response bytes.
     *
     * @author   Michele Bigi
     * @date     2026-07-06
     */
    [[nodiscard]] std::expected<Si4684DabDigRadStatus, Si4684Error>
    readDabDigRadStatus();

    /**
     * @brief    readDabEventStatus — read DAB event flags.
     *
     * @dname    readDabEventStatus
     * @return   Si4684DabEventStatus on success, or Si4684Error.
     * @pubstate reads DAB_GET_EVENT_STATUS response bytes.
     *
     * @author   Michele Bigi
     * @date     2026-07-06
     */
    [[nodiscard]] std::expected<Si4684DabEventStatus, Si4684Error>
    readDabEventStatus();

    /**
     * @brief    readDabServiceLinking — FIG 0/6 links for a service.
     *
     * @dname    readDabServiceLinking
     * @param    serviceId  Service id in the current ensemble.
     * @return   Reply bytes from RESP4 (AN649 Command 0xB7
     *           DAB_GET_SERVICE_LINKING_INFO, all link types), or error.
     * @pubstate sends one command and reads its reply.
     *
     * @author   Michele Bigi
     * @date     2026-10-21
     */
    [[nodiscard]] std::expected<std::vector<std::uint8_t>, Si4684Error>
    readDabServiceLinking(std::uint32_t serviceId);

    /**
     * @brief    readDabOeServices — FIG 0/24 ensembles carrying a service.
     *
     * @dname    readDabOeServices
     * @param    serviceId  Service id (current or linked).
     * @return   Reply bytes from RESP4 (AN649 Command 0xC1
     *           DAB_GET_OE_SERVICES_INFO), or error.
     * @pubstate sends one command and reads its reply.
     *
     * @author   Michele Bigi
     * @date     2026-10-21
     */
    [[nodiscard]] std::expected<std::vector<std::uint8_t>, Si4684Error>
    readDabOeServices(std::uint32_t serviceId);

    /**
     * @brief    readDabFreqInfo — FIG 0/21 frequency information.
     *
     * @dname    readDabFreqInfo
     * @return   Reply bytes from RESP4 (AN649 Command 0xBF
     *           DAB_GET_FREQ_INFO), or error.
     * @pubstate sends one command and reads its reply.
     *
     * @author   Michele Bigi
     * @date     2026-10-21
     */
    [[nodiscard]] std::expected<std::vector<std::uint8_t>, Si4684Error>
    readDabFreqInfo();

    /**
     * @brief    fetchDabServiceList — retrieve programmes for the ensemble.
     *
     * @dname    fetchDabServiceList
     * @return   Service rows on success, or Si4684Error.
     * @pubstate reads GET_DIGITAL_SERVICE_LIST chunks from the chip.
     *
     * @author   Michele Bigi
     * @date     2026-07-06
     */
    [[nodiscard]] std::expected<std::vector<Si4684DabService>, Si4684Error>
    fetchDabServiceList();

    /**
     * @brief    startDabService — start DAB audio for a programme.
     *
     * @dname    startDabService
     * @param    serviceId    Selected service identifier.
     * @param    componentId  Audio component within the service.
     * @param    type         Digital service type (audio by default).
     * @return   Ok on success, or Si4684Error.
     * @pubstate sends START_DIGITAL_SERVICE.
     *
     * @author   Michele Bigi
     * @date     2026-07-06
     */
    [[nodiscard]] std::expected<void, Si4684Error> startDabService(
        std::uint32_t serviceId,
        std::uint32_t componentId,
        Si4684DigitalServiceType type = Si4684DigitalServiceType::Audio);

    /**
     * @brief    stopDabService — stop active DAB audio (STOP_DIGITAL_SERVICE).
     *
     * @dname    stopDabService
     * @param    serviceId    Selected service identifier.
     * @param    componentId  Audio component within the service.
     * @param    type         Digital service type (audio by default).
     * @return   Ok on success, or Si4684Error.
     * @pubstate sends STOP_DIGITAL_SERVICE (AN649 opcode 0x82).
     *
     * @author   Michele Bigi
     * @date     2026-07-07
     */
    [[nodiscard]] std::expected<void, Si4684Error> stopDabService(
        std::uint32_t serviceId,
        std::uint32_t componentId,
        Si4684DigitalServiceType type = Si4684DigitalServiceType::Audio);

private:
    enum class Command : std::uint8_t {
        PowerUp = 0x01,
        HostLoad = 0x04,
        LoadInit = 0x06,
        BootCmd = 0x07,
        GetPartInfo = 0x08,
        GetSysState = 0x09,
        GetFuncInfo = 0x12,
        SetProperty = 0x13,
        FmTuneFreq = 0x30,
        FmSeekStart = 0x31,
        FmRsqStatus = 0x32,
        FmRdsStatus = 0x34,
        GetDigitalServiceList = 0x80,
        StartDigitalService = 0x81,
        StopDigitalService = 0x82,
        GetDigitalServiceData = 0x84,
        DabTuneFreq = 0xB0,
        DabDigRadStatus = 0xB2,
        DabGetEventStatus = 0xB3,
        DabGetServiceLinkingInfo = 0xB7,
        DabSetFreqList = 0xB8,
        DabGetFreqInfo = 0xBF,
        DabGetOeServicesInfo = 0xC1,
    };

    [[nodiscard]] std::expected<std::vector<std::uint8_t>, Si4684Error>
    dabQuery(Command cmd, std::span<const std::uint8_t> argsFrom2);

    [[nodiscard]] std::expected<void, Si4684Error> ensureBooted() const;
    [[nodiscard]] std::expected<void, Si4684Error> ensureBand(
        Si4684Band band) const;
    [[nodiscard]] std::expected<void, Si4684Error> waitCts();
    [[nodiscard]] std::expected<void, Si4684Error> waitStc(
        int maxRetries = 250);
    [[nodiscard]] std::expected<bool, Si4684Error> pollStc();
    [[nodiscard]] std::expected<void, Si4684Error> clearFmStc();
    [[nodiscard]] std::expected<void, Si4684Error> sendCommand(
        std::span<const std::uint8_t> bytes);
    [[nodiscard]] std::expected<void, Si4684Error> readRaw(
        std::span<std::uint8_t> buffer);
    [[nodiscard]] std::expected<void, Si4684Error> writeCommand(
        Command cmd, const std::uint8_t* payload, std::size_t length,
        std::uint8_t arg1 = 0x00U);
    [[nodiscard]] std::expected<void, Si4684Error> hostLoadBlob(
        const core::IFirmwareBlobReader& blob, std::size_t chunkPayload);
    [[nodiscard]] std::expected<void, Si4684Error> configureAfterBoot(
        Si4684Band band);
    [[nodiscard]] std::expected<void, Si4684Error> powerUpAndPatch(
        std::uint8_t xtalIbias, std::uint8_t xtalCtun,
        std::uint32_t xtalFreqHz);
    [[nodiscard]] std::expected<bool, Si4684Error> flashCommandOk(
        std::span<const std::uint8_t> bytes);
    [[nodiscard]] std::expected<void, Si4684Error> flashLoad(
        std::uint32_t offset);
    [[nodiscard]] std::expected<bool, Si4684Error> flashImageMatches(
        const core::IFirmwareBlobReader& image, std::uint32_t offset);
    [[nodiscard]] std::expected<void, Si4684Error> flashWriteImage(
        const core::IFirmwareBlobReader& image, std::uint32_t offset);

    Si4684Pins pins_;
    const core::IFirmwareBlobReader& patch_;
    const core::IFirmwareBlobReader& dabImage_;
    const core::IFirmwareBlobReader& fmImage_;
    bool booted_;
    Si4684Band loadedBand_;
    bool spiBusActive_;
    void* spiDevice_;
    std::optional<Si4684NvLayout> nvLayout_;
};

} // namespace si4684
