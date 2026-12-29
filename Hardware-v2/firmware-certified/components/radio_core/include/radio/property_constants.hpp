// uses-cert: stamp-file GOLD B7D1-BD2A-A6D6-E0A0
/// @file
/// Identifiers and values of the Si4684 properties. The values come from
/// the legacy driver (Si4684Driver.cpp, function configureAfterBoot).
/// Names and page numbers are those of AN649 Rev. 2.0 (PDF pages) and
/// AN851 Rev. 0.2, as quoted by the research notes; a comment says where
/// a source does not cover an identifier.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace radio {

/// Property the radio code sets. Only these can be sent.
enum class PropertyId : std::uint16_t {
    /// INT_CTL_ENABLE and INT_CTL_REPEAT, AN649 pp. 72-73 and 217-218.
    InterruptEnable = 0x0000,
    InterruptRepeat = 0x0001,
    /// DIGITAL_IO_OUTPUT_SELECT, _SAMPLE_RATE and _FORMAT, AN649 pp.
    /// 73-75 and 218-219.
    DigitalOutputSelect = 0x0200,
    DigitalOutputSampleRate = 0x0201,
    DigitalOutputFormat = 0x0202,
    /// AUDIO_ANALOG_VOLUME and AUDIO_MUTE, AN649 pp. 79 and 224;
    /// AUDIO_OUTPUT_CONFIG, pp. 80 and 225.
    AudioVolume = 0x0300,
    AudioMute = 0x0301,
    AudioOutputConfig = 0x0302,
    /// PIN_CONFIG_ENABLE, AN649 pp. 80 and 225.
    PinConfigEnable = 0x0800,
    /// TUNE_FE_VARM, VARB and CFG: varactor slope, intercept and front
    /// end switch. AN851 p. 23; AN649 pp. 83-84 (FM), 228-229 (DAB).
    FrontEndSlope = 0x1710,
    FrontEndIntercept = 0x1711,
    FrontEndConfig = 0x1712,
    /// FM_SEEK_BAND_BOTTOM and TOP, AN649 p. 85; the spacing is not in
    /// the research notes.
    FmSeekBottom = 0x3100,
    FmSeekTop = 0x3101,
    FmSeekSpacing = 0x3102,
    /// FM_VALID_RSSI_THRESHOLD, AN649 p. 87, and
    /// FM_VALID_SNR_THRESHOLD, p. 88.
    FmValidRssi = 0x3202,
    FmValidSnr = 0x3204,
    /// FM_AUDIO_DE_EMPHASIS, AN649 p. 112.
    FmDeEmphasis = 0x3900,
    /// FM_RDS_INTERRUPT_FIFO_COUNT and FM_RDS_CONFIG: no page quoted.
    FmRdsFifoDepth = 0x3C01,
    FmRdsConfig = 0x3C02,
    /// DIGITAL_SERVICE_INT_SOURCE, AN649 pp. 116 and 229-230.
    DabServiceIntSource = 0x8100,
    /// DIGITAL_SERVICE_RESTART_DELAY, AN649 pp. 116-117 and 230.
    DabServiceRestartDelay = 0x8101,
    /// DAB_VALID_RSSI_TIME, AN649 pp. 232-233.
    DabValidRssiTime = 0xB200,
    /// DAB_VALID_RSSI_THRESHOLD, AN649 p. 233.
    DabValidRssiThreshold = 0xB201,
    /// DAB_EVENT_INTERRUPT_SOURCE, AN649 pp. 235-236.
    DabEventIntSource = 0xB300,
    /// DAB_EVENT_MIN_SVRLIST_PERIOD, AN649 pp. 236-237.
    DabMinServiceListPeriod = 0xB301,
    /// DAB_EVENT_MIN_SVRLIST_PERIOD_RECONFIG, AN649 pp. 237-238.
    DabMinServiceListPeriodReconfig = 0xB302,
    /// DAB_EVENT_MIN_FREQINFO_PERIOD, AN649 p. 238.
    DabMinFreqInfoPeriod = 0xB303,
    /// DAB_XPAD_ENABLE, AN649 p. 239.
    DabXpadEnable = 0xB400,
    /// DAB_DRC_OPTION, AN649 p. 240.
    DabDrcOption = 0xB401,
    /// DAB_ACF_ENABLE, AN649 pp. 240-241.
    DabAcfEnable = 0xB500,
};

/// Event that raises INTB: its value is the bit in the INT_CTL properties.
enum class InterruptSource : std::uint16_t {
    /// STCIEN and STCREP: a tune or seek has ended.
    SeekTuneComplete = 0x0001,
};

/// Frame of the digital audio port: the value of property 0x0202.
enum class I2sFrameFormat : std::uint16_t {
    /// I2S, 24-bit samples in 32-bit slots.
    Philips24In32 = 0x1870,
};

/// Outputs enabled in PIN_CONFIG_ENABLE.
enum class DigitalOutput : std::uint16_t {
    /// I2SOUTEN and INTBOUTEN; the DAC stays off.
    I2sWithIntb = 0x8002,
};

/// Mute of the audio output.
enum class AudioMute : std::uint16_t {
    /// Both channels play.
    Unmuted = 0,
    /// Both channels are silent (MUTE_L and MUTE_R).
    Muted = 3,
};

/// Channels of the audio output (MONO bit).
enum class AudioChannels : std::uint16_t { Stereo = 0, Mono = 1 };

/// Block errors the RDS decoder accepts.
enum class RdsBlockTolerance : std::uint16_t {
    None = 0,
    UpToTwo = 1,
    UpToFive = 2,
    Uncorrectable = 3,
};

/// Time constant of the FM de-emphasis.
enum class FmDeEmphasis : std::uint16_t { Us75 = 0, Us50 = 1, Off = 2 };

/// ACF functions of DAB: soft mute (bit 0) and comfort noise (bit 1).
enum class DabAcf : std::uint16_t {
    None = 0,
    SoftMute = 1,
    ComfortNoise = 2,
    Both = 3,
};

/// XPAD types enabled for DAB. AN649 p. 239: bit 0 is DLS, bit 2 MOT
/// slideshow; the research notes do not name bits 1, 4 and 7.
enum class DabXpadSet : std::uint16_t { LegacySet = 0x0097 };

/// Data service events that raise an interrupt.
enum class DabServiceIntSource : std::uint16_t { DataReady = 0x0001 };

/// DAB events that raise an interrupt.
enum class DabEventSource : std::uint16_t {
    /// SRVLIST_INTEN: without it the service list is never ready.
    ServiceList = 0x0001,
    /// SRVLIST, FREQINFO, SERVLINK and OESERV: what service following
    /// listens to. The post-boot plan does not send it: following does,
    /// only while it is enabled.
    Following = 0x000F,
};

/// The DAB reception and event properties: an index into the tables
/// below.
enum class DabSetting : std::uint8_t {
    ServiceRestartDelay,
    ValidRssiTime,
    ValidRssiThreshold,
    MinServiceListPeriod,
    MinServiceListPeriodReconfig,
    MinFreqInfoPeriod,
    DrcOption,
};

/// Identifier of each DabSetting, in its order.
constexpr std::array<PropertyId, 7> kDabSettingIds = {
    PropertyId::DabServiceRestartDelay,
    PropertyId::DabValidRssiTime,
    PropertyId::DabValidRssiThreshold,
    PropertyId::DabMinServiceListPeriod,
    PropertyId::DabMinServiceListPeriodReconfig,
    PropertyId::DabMinFreqInfoPeriod,
    PropertyId::DabDrcOption};

/// Shortest time between two service lists, plain and after a
/// reconfiguration (DAB_EVENT_MIN_SVRLIST_PERIOD and _RECONFIG), in units
/// of 100 ms: the chip default of 1 s (AN649 p. 236-238). The legacy 0
/// let the partial lists out first.
constexpr std::uint16_t kDabListPeriod = 10;

/// Value of each DabSetting, in its order: the legacy ones, but the two
/// list periods.
constexpr std::array<std::uint16_t, 7> kDabSettingValues = {
    0x0064, 0x0000, 0x0080, kDabListPeriod, kDabListPeriod, 0x0000, 0x0002};

/// Varactor network codes of AN851, FM row.
constexpr std::uint16_t kFmFrontEndSlope = 0xEDB5;
constexpr std::uint16_t kFmFrontEndIntercept = 0x01E3;

/// DAB factory line: VARM -653 (0xFD73), VARB 160 (0x00A0), 46 at 5A and 4
/// at 13F. It is the curve of board 1 on 29/12/2026 (Architetto, C5),
/// channels 6D, 10C, 10D and 12A, bests 37, 25, 15 and 13, residuals 0.8,
/// -4.3, 4.6 and 0.8 steps, the free line: it fits the band. Source:
/// misure/tarature-29-12/22-antenna-final.json in
/// /mnt/project-files/firmware-certified. It was the DAB row of AN851,
/// VARM -1879 (0xF8A9) and VARB 454 (0x01C6), which gave 125 at 5A.
constexpr std::uint16_t kDabFrontEndSlope = 0xFD73;
constexpr std::uint16_t kDabFrontEndIntercept = 0x00A0;

/// Bit 0 VHFSW of FM_TUNE_FE_CFG and DAB_TUNE_FE_CFG (0x1712). In the
/// words of the datasheet: "VHFSW sets the open or closed state for the
/// front end switch. 0: Switch Open, 1: Switch Closed". The default is
/// Open in FM and Closed in DAB; a new value takes effect at the next
/// TUNE_FREQ. The other bits of the property stay 0.
enum class FrontEndSwitch : std::uint16_t { Open = 0, Closed = 1 };

/// The only sample rate of the audio bus: the DSP drives it at 48 kHz.
constexpr std::int32_t kBusSampleRateHz = 48000;

/// Loudest and silent step of the chip volume (AN649, property 0x0300
/// AUDIO_ANALOG_VOLUME, 0 to 63).
constexpr std::uint16_t kChipVolumeMax = 63;
constexpr std::uint16_t kChipVolumeMuted = 0;

/// RDSEN bit and positions of the two thresholds in FM_RDS_CONFIG.
constexpr std::uint16_t kRdsEnable = 0x0001;
constexpr unsigned kRdsToleranceBShift = 6;
constexpr unsigned kRdsToleranceCdShift = 4;

/// Seek spacings the chip accepts, in kHz (to be confirmed on AN649).
constexpr std::array<std::int32_t, 3> kFmSeekSpacingsKhz = {50, 100, 200};

}  // namespace radio
