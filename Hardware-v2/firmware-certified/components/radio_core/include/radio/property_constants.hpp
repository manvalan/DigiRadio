// uses-cert: stamp-file GOLD BEC0-9A31-207E-C13F
/// @file
/// Identifiers and values of the Si4684 properties. The source of every
/// value is the legacy driver (Si4684Driver.cpp, function
/// configureAfterBoot): none is checked against a document page yet.
/// Where the legacy driver cites AN649 or AN851 the comment says so.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace radio {

/// Property the radio code sets. Only these can be sent.
enum class PropertyId : std::uint16_t {
    /// AN649 INT_CTL_ENABLE and INT_CTL_REPEAT.
    InterruptEnable = 0x0000,
    InterruptRepeat = 0x0001,
    /// AN649 DIGITAL_IO_OUTPUT_SELECT; the two that follow are not named.
    DigitalOutputSelect = 0x0200,
    DigitalOutputSampleRate = 0x0201,
    DigitalOutputFormat = 0x0202,
    /// AN649 audio volume, mute (not named) and output configuration.
    AudioVolume = 0x0300,
    AudioMute = 0x0301,
    AudioOutputConfig = 0x0302,
    /// AN649 PIN_CONFIG_ENABLE.
    PinConfigEnable = 0x0800,
    /// AN851 varactor tuning: slope, intercept and front end switch.
    FrontEndSlope = 0x1710,
    FrontEndIntercept = 0x1711,
    FrontEndEnable = 0x1712,
    /// AN649 FM seek band and spacing.
    FmSeekBottom = 0x3100,
    FmSeekTop = 0x3101,
    FmSeekSpacing = 0x3102,
    /// AN649 FM valid tune thresholds.
    FmValidRssi = 0x3202,
    FmValidSnr = 0x3204,
    /// AN649 FM de-emphasis, RDS FIFO depth and RDS configuration.
    FmDeEmphasis = 0x3900,
    FmRdsFifoDepth = 0x3C01,
    FmRdsConfig = 0x3C02,
    /// Not named by the legacy driver.
    DabServiceIntSource = 0x8100,
    Dab8101 = 0x8101,
    DabB200 = 0xB200,
    DabB201 = 0xB201,
    /// AN649 DAB_EVENT_INTERRUPT_SOURCE.
    DabEventIntSource = 0xB300,
    DabB301 = 0xB301,
    DabB302 = 0xB302,
    DabB303 = 0xB303,
    /// XPAD types; not named.
    DabXpadEnable = 0xB400,
    DabB401 = 0xB401,
    /// AN649 DAB_ACF_ENABLE.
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

/// XPAD types enabled for DAB (bits not named by the legacy driver).
enum class DabXpadSet : std::uint16_t { LegacySet = 0x0097 };

/// Data service events that raise an interrupt.
enum class DabServiceIntSource : std::uint16_t { DataReady = 0x0001 };

/// DAB events that raise an interrupt.
enum class DabEventSource : std::uint16_t {
    /// SRVLIST_INTEN: without it the service list is never ready.
    ServiceList = 0x0001,
};

/// The seven DAB properties with no name yet: an index into the tables
/// below.
enum class DabLegacySetting : std::uint8_t {
    P8101,
    PB200,
    PB201,
    PB301,
    PB302,
    PB303,
    PB401,
};

/// Identifier of each DabLegacySetting, in its order.
constexpr std::array<PropertyId, 7> kDabLegacyIds = {
    PropertyId::Dab8101, PropertyId::DabB200, PropertyId::DabB201,
    PropertyId::DabB301, PropertyId::DabB302, PropertyId::DabB303,
    PropertyId::DabB401};

/// Legacy value of each DabLegacySetting, in its order.
constexpr std::array<std::uint16_t, 7> kDabLegacyValues = {
    0x0064, 0x0000, 0x0080, 0x0000, 0x0000, 0x0000, 0x0002};

/// Varactor network codes of AN851, FM row and DAB row.
constexpr std::uint16_t kFmFrontEndSlope = 0xEDB5;
constexpr std::uint16_t kFmFrontEndIntercept = 0x01E3;
constexpr std::uint16_t kDabFrontEndSlope = 0xF8A9;
constexpr std::uint16_t kDabFrontEndIntercept = 0x01C6;

/// Value that switches the front end on (property 0x1712).
constexpr std::uint16_t kFrontEndOn = 0x0001;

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
