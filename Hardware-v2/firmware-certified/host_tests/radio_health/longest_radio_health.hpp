// uses-cert: stamp-file GOLD EAFB-055E-01E2-C9FC
/// @file
/// The radio health with every value at the longest text the card can give
/// it: the declared worst cases of "radio" and of "radio_extra".
#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>

#include "radio/dab_constants.hpp"
#include "radio/radio_health.hpp"
#include "radio/radio_health_constants.hpp"
#include "radio/slide_health.hpp"
#include "radio_health/store_member_constants.hpp"
#include "radio_health/xtal_member_constants.hpp"
#include "../longest_words.hpp"

namespace radio_health_test {

using boot_test::longestAt;
using boot_test::longestOf;

/// A DAB measure with every number at the widest text it can have, on the
/// channel with the longest name.
// uses-cert: stamp GOLD E221-0046-AAB3-0472
inline radio::DabSignal widestDab()
{
    using Level = std::numeric_limits<std::int8_t>;
    using Byte = std::numeric_limits<std::uint8_t>;
    using Count = std::numeric_limits<std::uint16_t>;
    const radio::DabChannelIndex channel{
        static_cast<radio::DabChannelIndex::Rep>(
            longestAt(radio::kDabChannelNames))};
    return radio::DabSignal{
        .levels = {Level::min(),
                   core::Level<core::dB>{Level::min()},
                   core::Level<core::dB>{Byte::max()}},
        .fic = {core::Ratio<core::percent>{Byte::max()}, Count::max(),
                true},
        .lock = {radio::Acquisition::Acquired,
                 radio::SignalValidity::Valid, channel}};
}

/// An image of the largest size whose CRC differs.
// uses-cert: stamp GOLD 75D6-3AC6-A2C2-E7FC
inline radio::ImageReport widestImage()
{
    return radio::ImageReport{
        core::Size<core::bytes>{std::numeric_limits<std::uint32_t>::max()},
        core::Crc32{std::numeric_limits<std::uint32_t>::max()},
        radio::ImageVerdict::Bad};
}

/// The store at its longest: the longest state, the internal copy with the
/// longest reason, the longest outcome of the copy and widest images.
// uses-cert: stamp GOLD 825C-560B-D1D0-6E4F
inline radio::ImagesReport longestStore()
{
    using radio_health::kFallbackReasonNames;
    radio::ImagesReport images{radio::SourceChoice::internal(
        longestOf<radio::FallbackReason>(kFallbackReasonNames))};
    images.store.state =
        longestOf<radio::StoreState>(radio_health::kStoreStateNames);
    images.store.images.fill(widestImage());
    images.mirror = longestOf<radio::MirrorOutcome>(
        radio_health::kMirrorOutcomeNames);
    return images;
}

/// The crystal at its longest: the largest values, the longest origin and
/// the longest state of both records.
// uses-cert: stamp GOLD 62DF-F2A4-61E2-F7EF
inline radio::ResolvedCrystal longestCrystal()
{
    using radio_health::kRecordStateNames;
    const auto record = longestOf<radio::RecordState>(kRecordStateNames);
    return radio::ResolvedCrystal{
        radio::PowerUpParams{
            radio::CrystalBias::fixed(radio::CrystalBiasRange::kMax),
            radio::CrystalFrequency::fixed(
                radio::CrystalFrequencyRange::kMax),
            radio::CrystalTrim::fixed(radio::CrystalTrimRange::kMax)},
        longestOf<radio::CrystalOrigin>(radio_health::kOriginNames), record,
        record};
}

/// A powered DAB radio that did not boot, after the longest boot, with the
/// longest error, the widest measure, the longest store and crystal.
// uses-cert: stamp GOLD A281-E256-1B21-B567
inline radio::RadioHealth longestRadio()
{
    radio::RadioHealth health{};
    health.analog = radio::AnalogSupply::On;
    health.chip = radio::RadioBoot{
        radio::Band::Dab, radio::ChipRun::NotBooted,
        core::Delay<core::ms>{std::numeric_limits<std::uint32_t>::max()}};
    health.dab = widestDab();
    health.lastError = longestOf<radio::RadioError>(radio::kRadioErrorNames);
    health.images = longestStore();
    health.crystal = longestCrystal();
    return health;
}

/// The slideshow in the PSRAM with the widest counters.
// uses-cert: stamp GOLD 58A4-7EB0-4AA7-4CC2
inline radio::SlideHealth widestSlides()
{
    const std::uint32_t most = std::numeric_limits<std::uint32_t>::max();
    return radio::SlideHealth{radio::SlideMemoryState::Psram, {most, most}};
}

}  // namespace radio_health_test
