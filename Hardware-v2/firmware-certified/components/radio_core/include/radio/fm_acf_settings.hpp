// uses-cert: stamp-file GOLD 1863-5AC0-7E41-D915
/// @file
/// Values of the FM soft mute, high cut and blend properties (0x3500 to
/// 0x370B, AN649 Rev. 2.0 pp. 99-111): each type refuses what the chip
/// cannot take and gives the code the chip expects. Header only, like
/// fm_settings.hpp, so that the profiles are compile-time constants.
#pragma once

#include <cstdint>
#include <expected>

#include "core/quantity.hpp"
#include "radio/fm_acf_ranges.hpp"
#include "radio/property_units.hpp"
#include "radio/radio_constants.hpp"
#include "radio/radio_error.hpp"

namespace radio {

/// Two counts in one property code: high byte first, low byte second.
/// A negative count goes in as its two's complement byte.
// uses-cert: stamp GOLD 5DFA-C540-22E6-C42F
[[nodiscard]] constexpr std::uint16_t acfBytePair(std::int32_t high,
                                                  std::int32_t low) noexcept
{
    const auto top = static_cast<std::uint8_t>(high);
    const auto bottom = static_cast<std::uint8_t>(low);
    return static_cast<std::uint16_t>((top << kBitsPerByte) | bottom);
}

/// True when value is in [lowest, highest].
template <typename Q>
// uses-cert: stamp GOLD 40FC-0700-66FC-8554
[[nodiscard]] constexpr bool acfWithin(Q value, Q lowest,
                                       Q highest) noexcept
{
    return value >= lowest && value <= highest;
}

/// XMAX and XMIN of a metric (the *_LIMITS properties). XMAX is where
/// the function is least active (full separation, highest cut, least
/// attenuation), XMIN where it is most active.
// uses-cert: stamp GOLD 67B8-2866-4A89-2254
template <AcfMetric M>
class AcfLimits {
public:
    /// Unit of a limit: dBuV, dB or percent.
    using Value = typename AcfMetricRange<M>::Value;

    /// Accepts two limits in the range of the metric, XMAX above XMIN
    /// (below it for the multipath); BadArgument otherwise.
    // uses-cert: stamp GOLD 4B4B-2A73-AFFF-3FE2
    [[nodiscard]] static constexpr RadioResult<AcfLimits> make(
        Value xmax, Value xmin) noexcept
    {
        if (!inRange(xmax) || !inRange(xmin) || !inOrder(xmax, xmin)) {
            return std::unexpected(RadioError::BadArgument);
        }
        return AcfLimits{xmax, xmin};
    }

    /// Limit of the least action.
    // uses-cert: stamp GOLD C86C-4B73-CB30-3B5A
    [[nodiscard]] constexpr Value xmax() const noexcept { return xmax_; }

    /// Limit of the most action.
    // uses-cert: stamp GOLD 6C66-93CF-6585-B06C
    [[nodiscard]] constexpr Value xmin() const noexcept { return xmin_; }

    /// Code of the property: high byte XMAX, low byte XMIN.
    // uses-cert: stamp GOLD DD6B-BF0B-6BAD-61B9
    [[nodiscard]] constexpr std::uint16_t code() const noexcept
    {
        return acfBytePair(xmax_.value(), xmin_.value());
    }

private:
    using Range = AcfMetricRange<M>;

    // uses-cert: stamp GOLD FDA4-0538-93DB-6976
    constexpr AcfLimits(Value xmax, Value xmin) noexcept
        : xmax_(xmax), xmin_(xmin)
    {
    }

    /// True inside the range of the metric.
    // uses-cert: stamp GOLD 540B-33B3-382F-0EB0
    [[nodiscard]] static constexpr bool inRange(Value limit) noexcept
    {
        return acfWithin(limit, Range::kMin, Range::kMax);
    }

    /// True when XMAX and XMIN are in the order of the metric.
    // uses-cert: stamp GOLD E556-764E-4387-46B2
    [[nodiscard]] static constexpr bool inOrder(Value xmax,
                                                Value xmin) noexcept
    {
        if constexpr (Range::kOrder == AcfOrder::MaxAboveMin) {
            return xmax > xmin;
        }
        return xmax < xmin;
    }

    Value xmax_;
    Value xmin_;
};

/// YMAX and YMIN of the high cut (the *_CUTOFF_FREQ properties): the
/// audio cut-off at XMAX and at XMIN of its metric.
// uses-cert: stamp GOLD EE33-4543-423A-C807
class HighCutRange {
public:
    /// Accepts two frequencies in 0..20 kHz on the 100 Hz grid, YMAX
    /// above YMIN; BadArgument otherwise.
    // uses-cert: stamp GOLD 332F-DDB3-8DE1-18B5
    [[nodiscard]] static constexpr RadioResult<HighCutRange> make(
        Hertz ymax, Hertz ymin) noexcept
    {
        if (!isCutoff(ymax) || !isCutoff(ymin) || ymax <= ymin) {
            return std::unexpected(RadioError::BadArgument);
        }
        return HighCutRange{ymax, ymin};
    }

    /// Code of the property: high byte YMAX, low byte YMIN, in 100 Hz.
    // uses-cert: stamp GOLD 81A8-5749-B236-E8E7
    [[nodiscard]] constexpr std::uint16_t code() const noexcept
    {
        return acfBytePair(ymax_.value() / kHighCutStep.value(),
                           ymin_.value() / kHighCutStep.value());
    }

private:
    // uses-cert: stamp GOLD 7796-B840-4894-6E92
    constexpr HighCutRange(Hertz ymax, Hertz ymin) noexcept
        : ymax_(ymax), ymin_(ymin)
    {
    }

    /// True inside 0..20 kHz and on the 100 Hz grid.
    // uses-cert: stamp GOLD 63A2-A67E-81D1-A208
    [[nodiscard]] static constexpr bool isCutoff(Hertz cutoff) noexcept
    {
        return acfWithin(cutoff, kHighCutMin, kHighCutMax) &&
               cutoff.value() % kHighCutStep.value() == 0;
    }

    Hertz ymax_;
    Hertz ymin_;
};

/// Attack and release times of one metric of a function.
// uses-cert: stamp GOLD 7E62-0AB7-1001-A894
template <AcfFeature F>
class AcfTimes {
public:
    /// Accepts two times in the range of the function; BadArgument
    /// otherwise.
    // uses-cert: stamp GOLD DAE9-EA25-67C0-951E
    [[nodiscard]] static constexpr RadioResult<AcfTimes> make(
        core::Delay<core::ms> attack, core::Delay<core::ms> release) noexcept
    {
        if (!isTime(attack) || !isTime(release)) {
            return std::unexpected(RadioError::BadArgument);
        }
        return AcfTimes{attack, release};
    }

    /// Time to act more (stereo to mono, cut down, attenuate).
    // uses-cert: stamp GOLD 9789-B958-99AF-4B3D
    [[nodiscard]] constexpr core::Delay<core::ms> attack() const noexcept
    {
        return attack_;
    }

    /// Time to act less (mono to stereo, cut up, release).
    // uses-cert: stamp GOLD FE3A-A66C-8E69-188E
    [[nodiscard]] constexpr core::Delay<core::ms> release() const noexcept
    {
        return release_;
    }

private:
    using Range = AcfTimeRange<F>;

    // uses-cert: stamp GOLD 463C-BCAF-6E5B-EE75
    constexpr AcfTimes(core::Delay<core::ms> attack,
                       core::Delay<core::ms> release) noexcept
        : attack_(attack), release_(release)
    {
    }

    /// True inside the range of the function.
    // uses-cert: stamp GOLD 2629-A539-FBF7-B8FB
    [[nodiscard]] static constexpr bool isTime(
        core::Delay<core::ms> time) noexcept
    {
        return acfWithin(time, Range::kMin, Range::kMax);
    }

    core::Delay<core::ms> attack_;
    core::Delay<core::ms> release_;
};

/// Least and most attenuation of the soft mute
/// (FM_SOFTMUTE_SNR_ATTENUATION, 0x3501).
// uses-cert: stamp GOLD 2E41-D417-EB50-B9D8
class SoftMuteDepth {
public:
    /// Accepts two attenuations in 0..31 dB, the least not above the
    /// most; BadArgument otherwise.
    // uses-cert: stamp GOLD B110-DDB5-7839-9EBF
    [[nodiscard]] static constexpr RadioResult<SoftMuteDepth> make(
        Decibel least, Decibel most) noexcept
    {
        if (!isDepth(least) || !isDepth(most) || least > most) {
            return std::unexpected(RadioError::BadArgument);
        }
        return SoftMuteDepth{least, most};
    }

    /// Code of the property: high byte ATTENMIN, low byte ATTENMAX, as
    /// the factory code 0x0008 (0 dB and 8 dB) reads.
    // uses-cert: stamp GOLD CB96-C8D4-6D9C-C749
    [[nodiscard]] constexpr std::uint16_t code() const noexcept
    {
        return acfBytePair(least_.value(), most_.value());
    }

private:
    // uses-cert: stamp GOLD D524-8B7B-DFEB-A7AD
    constexpr SoftMuteDepth(Decibel least, Decibel most) noexcept
        : least_(least), most_(most)
    {
    }

    /// True inside 0..31 dB.
    // uses-cert: stamp GOLD 7FD9-786D-57C0-182A
    [[nodiscard]] static constexpr bool isDepth(Decibel depth) noexcept
    {
        return acfWithin(depth, kSoftMuteAttenuationMin,
                         kSoftMuteAttenuationMax);
    }

    Decibel least_;
    Decibel most_;
};

/// Soft mute: on the SNR only (0x3500 to 0x3503).
// uses-cert: stamp GOLD 2F9C-8028-F624-DC65
struct FmSoftMute {
    /// XMAX (least attenuation) and XMIN (most attenuation).
    AcfLimits<AcfMetric::Snr> limits;
    /// Attenuation at XMAX and at XMIN.
    SoftMuteDepth depth;
    /// Attack and release.
    AcfTimes<AcfFeature::SoftMute> times;
};

/// High cut on one metric: limits, cut-off frequencies and times.
// uses-cert: stamp GOLD C891-894F-3D9B-4411
template <AcfMetric M>
struct HighCutRule {
    /// XMAX (highest cut-off) and XMIN (lowest cut-off).
    AcfLimits<M> limits;
    /// Cut-off at XMAX and at XMIN.
    HighCutRange cutoff;
    /// Attack and release.
    AcfTimes<AcfFeature::HighCut> times;
};

/// High cut on RSSI, SNR and multipath (0x3600 to 0x360B).
// uses-cert: stamp GOLD E1D6-3CD0-4B2F-F976
struct FmHighCut {
    /// On the RSSI (0x3600 to 0x3603).
    HighCutRule<AcfMetric::Rssi> rssi;
    /// On the SNR (0x3604 to 0x3607).
    HighCutRule<AcfMetric::Snr> snr;
    /// On the multipath (0x3608 to 0x360B).
    HighCutRule<AcfMetric::Multipath> multipath;
};

/// Stereo-mono blend on one metric: limits and times.
// uses-cert: stamp GOLD 1B2A-B408-59C0-342A
template <AcfMetric M>
struct BlendRule {
    /// XMAX (full separation) and XMIN (mono).
    AcfLimits<M> limits;
    /// Attack (stereo to mono) and release (mono to stereo).
    AcfTimes<AcfFeature::Blend> times;
};

/// Blend on RSSI, SNR and multipath (0x3700 to 0x370B).
// uses-cert: stamp GOLD 77FE-CEDF-CE42-59DB
struct FmBlend {
    /// On the RSSI (0x3700, 0x3702, 0x3703).
    BlendRule<AcfMetric::Rssi> rssi;
    /// On the SNR (0x3704, 0x3706, 0x3707).
    BlendRule<AcfMetric::Snr> snr;
    /// On the multipath (0x3708, 0x370A, 0x370B).
    BlendRule<AcfMetric::Multipath> multipath;
};

/// Every value of the FM soft mute, high cut and blend: what the
/// post-boot plan gives the chip as one object.
// uses-cert: stamp GOLD 24C0-A9EA-B4D1-27DB
struct FmAcfProfile {
    /// Soft mute.
    FmSoftMute softMute;
    /// High cut.
    FmHighCut highCut;
    /// Blend.
    FmBlend blend;
};

}  // namespace radio
