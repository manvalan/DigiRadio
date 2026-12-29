// uses-cert: stamp-file GOLD 6EA9-4172-D16E-3AEE
/// @file
/// Properties of the FM soft mute, high cut and blend (0x3500 to 0x370B).
#pragma once

#include <array>
#include <cstdint>

#include "radio/fm_acf_settings.hpp"
#include "radio/property.hpp"
#include "radio/property_constants.hpp"
#include "radio/property_lists.hpp"

namespace radio {

/// Makes the list of the FM soft mute, high cut and blend properties of
/// a profile, in the order of their identifiers.
// uses-cert: stamp GOLD 1306-9C0E-987D-E5A8
class FmAcfProperties {
public:
    /// The properties of the profile: soft mute, high cut, blend.
    // uses-cert: stamp GOLD 78E7-0D40-D494-29BD
    [[nodiscard]] static constexpr std::array<Property, kFmAcfCount> of(
        const FmAcfProfile& profile) noexcept
    {
        const FmSoftMute& mute = profile.softMute;
        const auto softMute =
            shaped(kFmSoftMuteIds, {mute.limits.code(), mute.depth.code()},
                   mute.times);
        return joined(joined(softMute, highCut(profile.highCut)),
                      blend(profile.blend));
    }

private:
    /// Codes of the limits and of the attenuation or cut-off.
    // uses-cert: stamp GOLD 5610-BA41-45ED-BB6F
    struct ShapedCodes {
        /// Code of the *_LIMITS property.
        std::uint16_t limits;
        /// Code of the *_ATTENUATION or *_CUTOFF_FREQ property.
        std::uint16_t shape;
    };

    /// High cut on RSSI, SNR and multipath.
    [[nodiscard]] static constexpr std::array<Property, kFmHighCutCount>
    // uses-cert: stamp GOLD B2ED-AC66-10E3-25A4
    highCut(const FmHighCut& cut) noexcept
    {
        return joined(joined(highCutRule(kFmHighCutRssiIds, cut.rssi),
                             highCutRule(kFmHighCutSnrIds, cut.snr)),
                      highCutRule(kFmHighCutMultipathIds, cut.multipath));
    }

    /// High cut on one metric.
    template <AcfMetric M>
    [[nodiscard]] static constexpr std::array<Property, kAcfShapedCount>
    // uses-cert: stamp GOLD C983-2863-56BC-68E6
    highCutRule(const AcfShapedIds& ids, const HighCutRule<M>& rule) noexcept
    {
        return shaped(ids, {rule.limits.code(), rule.cutoff.code()},
                      rule.times);
    }

    /// Blend on RSSI, SNR and multipath.
    // uses-cert: stamp GOLD CACC-A9AF-1A27-5DAF
    [[nodiscard]] static constexpr std::array<Property, kFmBlendCount> blend(
        const FmBlend& blend) noexcept
    {
        return joined(joined(blendRule(kFmBlendRssiIds, blend.rssi),
                             blendRule(kFmBlendSnrIds, blend.snr)),
                      blendRule(kFmBlendMultipathIds, blend.multipath));
    }

    /// Blend on one metric: limits, attack and release.
    template <AcfMetric M>
    [[nodiscard]] static constexpr std::array<Property, kAcfBlendCount>
    // uses-cert: stamp GOLD 2BA5-17EF-D3C8-9750
    blendRule(const AcfBlendIds& ids, const BlendRule<M>& rule) noexcept
    {
        return {coded(ids.limits, rule.limits.code()),
                timed(ids.attack, rule.times.attack()),
                timed(ids.release, rule.times.release())};
    }

    /// Limits, attenuation or cut-off, attack and release of one metric.
    template <AcfFeature F>
    [[nodiscard]] static constexpr std::array<Property, kAcfShapedCount>
    // uses-cert: stamp GOLD DFF6-D35C-30BB-B1F1
    shaped(const AcfShapedIds& ids, const ShapedCodes& codes,
           const AcfTimes<F>& times) noexcept
    {
        return {coded(ids.limits, codes.limits),
                coded(ids.shape, codes.shape),
                timed(ids.attack, times.attack()),
                timed(ids.release, times.release())};
    }

    /// A property with its code.
    // uses-cert: stamp GOLD B3C2-8D86-9E49-A36B
    [[nodiscard]] static constexpr Property coded(
        PropertyId id, std::uint16_t code) noexcept
    {
        return {id, PropertyValue{code}};
    }

    /// A time property: its code is the count of milliseconds, which the
    /// range of AcfTimes keeps within 16 bits.
    // uses-cert: stamp GOLD 2475-91FE-8501-E572
    [[nodiscard]] static constexpr Property timed(
        PropertyId id, core::Delay<core::ms> time) noexcept
    {
        return coded(id, static_cast<std::uint16_t>(time.value()));
    }
};

}  // namespace radio
