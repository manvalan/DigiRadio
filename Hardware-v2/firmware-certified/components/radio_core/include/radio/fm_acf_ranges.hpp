// uses-cert: stamp-file GOLD AA7F-6BF6-F162-69B7
/// @file
/// Ranges of the FM soft mute, high cut and blend properties (0x3500 to
/// 0x370B), and the units they are written in. Source: AN649 Rev. 2.0,
/// pp. 99-111, as quoted by the research notes (1-obiettivo-ricerca.md
/// sections 3.1-3.3 and ricerca/si4684-funzioni-elenco.md).
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace radio {

/// The measure of the signal a limit pair is set on.
enum class AcfMetric : std::uint8_t { Rssi, Snr, Multipath };

/// How the two limits of a pair are ordered.
enum class AcfOrder : std::uint8_t {
    /// XMAX above XMIN: a larger RSSI or SNR is a better signal.
    MaxAboveMin,
    /// XMAX below XMIN: the multipath limits are "negated" (AN649
    /// p. 105 and p. 110), a smaller multipath is a better signal.
    MaxBelowMin,
};

/// The automatic function a pair of times belongs to.
enum class AcfFeature : std::uint8_t { SoftMute, HighCut, Blend };

/// Unit and range of the limits of a metric.
template <AcfMetric M>
struct AcfMetricRange;

/// RSSI limits: dBuV, -20 to 120 (0x3600 and 0x3700, AN649 pp. 101 and
/// 107).
// uses-cert: stamp GOLD B5EA-F9E6-A2D8-C5F4
template <>
struct AcfMetricRange<AcfMetric::Rssi> {
    /// Unit of a limit.
    using Value = core::Level<core::dBuV>;
    /// Lowest limit the chip takes.
    static constexpr Value kMin{-20};
    /// Highest limit the chip takes.
    static constexpr Value kMax{120};
    /// Order of XMAX and XMIN.
    static constexpr AcfOrder kOrder = AcfOrder::MaxAboveMin;
};

/// SNR limits: dB, -20 to 64 (0x3500, 0x3604 and 0x3704, AN649 pp. 99,
/// 103 and 109).
// uses-cert: stamp GOLD 1402-CF60-47D3-AF40
template <>
struct AcfMetricRange<AcfMetric::Snr> {
    /// Unit of a limit.
    using Value = core::Level<core::dB>;
    /// Lowest limit the chip takes.
    static constexpr Value kMin{-20};
    /// Highest limit the chip takes.
    static constexpr Value kMax{64};
    /// Order of XMAX and XMIN.
    static constexpr AcfOrder kOrder = AcfOrder::MaxAboveMin;
};

/// Multipath limits: percent of AM modulation at 1 kHz, 0 to 255, XMAX
/// below XMIN (0x3608 and 0x3708, AN649 pp. 105 and 110).
// uses-cert: stamp GOLD D268-5827-FB6C-2CEC
template <>
struct AcfMetricRange<AcfMetric::Multipath> {
    /// Unit of a limit.
    using Value = core::Ratio<core::percent>;
    /// Lowest limit the chip takes.
    static constexpr Value kMin{0};
    /// Highest limit the chip takes.
    static constexpr Value kMax{255};
    /// Order of XMAX and XMIN.
    static constexpr AcfOrder kOrder = AcfOrder::MaxBelowMin;
};

/// Range of the attack and release times of a function.
template <AcfFeature F>
struct AcfTimeRange;

/// Soft mute times: 16 to 65535 ms (0x3502-0x3503, AN649 pp. 100-101).
// uses-cert: stamp GOLD 8312-F593-44F7-12D4
template <>
struct AcfTimeRange<AcfFeature::SoftMute> {
    /// Shortest time the chip takes.
    static constexpr core::Delay<core::ms> kMin{16};
    /// Longest time the chip takes.
    static constexpr core::Delay<core::ms> kMax{65535};
};

/// High cut times: 1 to 65535 ms (0x3602-0x3603, 0x3606-0x3607,
/// 0x360A-0x360B, AN649 pp. 102-107).
// uses-cert: stamp GOLD A550-A1BD-FBDE-E678
template <>
struct AcfTimeRange<AcfFeature::HighCut> {
    /// Shortest time the chip takes.
    static constexpr core::Delay<core::ms> kMin{1};
    /// Longest time the chip takes.
    static constexpr core::Delay<core::ms> kMax{65535};
};

/// Blend times: 16 to 65535 ms (0x3702-0x3703, 0x3706-0x3707,
/// 0x370A-0x370B, AN649 pp. 108-111).
// uses-cert: stamp GOLD 9165-3D61-DB4C-D09D
template <>
struct AcfTimeRange<AcfFeature::Blend> {
    /// Shortest time the chip takes.
    static constexpr core::Delay<core::ms> kMin{16};
    /// Longest time the chip takes.
    static constexpr core::Delay<core::ms> kMax{65535};
};

/// High cut frequencies (CUTOFF_FREQ, 0x3601, 0x3605, 0x3609): YMAX and
/// YMIN in units of 100 Hz. The properties take 0 to 200, but
/// FM_ACF_STATUS reports only 10 to 200 (AN649 p. 35), so the firmware
/// writes 1 to 20 kHz: a cutoff it writes is always one it can read back.
constexpr core::Frequency<core::Hz> kHighCutStep{100};
constexpr core::Frequency<core::Hz> kHighCutMin{1000};
constexpr core::Frequency<core::Hz> kHighCutMax{20000};

/// Soft mute attenuation (FM_SOFTMUTE_SNR_ATTENUATION, 0x3501, AN649
/// p. 100): 0 to 31 dB.
constexpr core::Level<core::dB> kSoftMuteAttenuationMin{0};
constexpr core::Level<core::dB> kSoftMuteAttenuationMax{31};

}  // namespace radio
