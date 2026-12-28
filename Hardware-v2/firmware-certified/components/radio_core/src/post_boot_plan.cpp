// uses-cert: stamp-file GOLD 324D-B3F7-2F93-9538
/// @file
/// Properties the running application of each band is given.

#include "radio/post_boot_plan.hpp"

#include <array>
#include <bit>
#include <cstddef>
#include <utility>

#include "radio/audio_properties.hpp"
#include "radio/dab_properties.hpp"
#include "radio/fm_properties.hpp"
#include "radio/front_end_properties.hpp"
#include "radio/interrupt_properties.hpp"
#include "radio/post_boot_constants.hpp"

namespace radio {

namespace {

/// The properties of first followed by those of second.
template <std::size_t A, std::size_t B, std::size_t... I>
// uses-cert: stamp GOLD BD48-3701-A2DD-286C
constexpr std::array<Property, A + B> joined(
    const std::array<Property, A>& first,
    const std::array<Property, B>& second,
    std::index_sequence<I...>) noexcept
{
    return {(I < A ? first[I] : second[I - A])...};
}

/// The three parts of the list of a band, in order.
template <std::size_t A, std::size_t B, std::size_t C>
// uses-cert: stamp GOLD 03AE-A52A-79F2-C913
constexpr auto assembled(const std::array<Property, A>& head,
                         const std::array<Property, B>& band,
                         const std::array<Property, C>& tail) noexcept
{
    const auto start =
        joined(head, band, std::make_index_sequence<A + B>{});
    return joined(start, tail, std::make_index_sequence<A + B + C>{});
}

/// Sent first for both bands: INTB on the end of a tune.
constexpr std::array kInterrupts{
    InterruptProperties::enable(InterruptSource::SeekTuneComplete),
    InterruptProperties::repeat(InterruptSource::SeekTuneComplete),
};

/// FM front end, seek, RDS and validity.
constexpr std::array kFmOnly{
    FrontEndProperties::slope(FrontEndCalibration::fm()),
    FrontEndProperties::intercept(FrontEndCalibration::fm()),
    FrontEndProperties::vhfSwitch(FrontEndSwitch::Open),
    FmProperties::seekBottom(*FmSeekBand::make(kSeekBottom, kSeekTop)),
    FmProperties::seekTop(*FmSeekBand::make(kSeekBottom, kSeekTop)),
    FmProperties::seekSpacing(*FmSeekSpacing::make(kSeekStep)),
    FmProperties::rdsConfig(RdsConfig::make(RdsBlockTolerance::UpToFive,
                                            RdsBlockTolerance::UpToFive)),
    FmProperties::rdsFifoDepth(*RdsFifoDepth::make(kRdsFifoGroups)),
    FmProperties::deEmphasis(FmDeEmphasis::Us50),
    FmProperties::validRssi({kValidRssiThreshold}),
    FmProperties::validSnr({kValidSnrThreshold}),
};

/// DAB front end, reception settings and interrupts. The front end switch
/// is closed after the reception settings, in the order of the legacy
/// driver; it acts from the next tune.
constexpr std::array kDabOnly{
    FrontEndProperties::slope(FrontEndCalibration::dab()),
    FrontEndProperties::intercept(FrontEndCalibration::dab()),
    DabProperties::setting(DabSetting::ServiceRestartDelay),
    DabProperties::setting(DabSetting::ValidRssiTime),
    DabProperties::setting(DabSetting::ValidRssiThreshold),
    DabProperties::setting(DabSetting::MinServiceListPeriod),
    DabProperties::setting(DabSetting::MinServiceListPeriodReconfig),
    DabProperties::setting(DabSetting::MinFreqInfoPeriod),
    DabProperties::setting(DabSetting::DrcOption),
    DabProperties::acf(DabAcf::None),
    DabProperties::xpad(DabXpadSet::LegacySet),
    FrontEndProperties::vhfSwitch(FrontEndSwitch::Closed),
    DabProperties::serviceIntSource(DabServiceIntSource::DataReady),
    DabProperties::eventIntSource(DabEventSource::ServiceList),
};

/// Sent last for both bands: the I2S port and the audio output.
constexpr std::array kAudio{
    DigitalAudioProperties::slavePort(),
    DigitalAudioProperties::format(I2sFrameFormat::Philips24In32),
    DigitalAudioProperties::sampleRate(
        *AudioSampleRate::make(
            Hertz{kBusSampleRateHz})),
    DigitalAudioProperties::outputEnable(DigitalOutput::I2sWithIntb),
    DigitalAudioProperties::mute(AudioMute::Unmuted),
    DigitalAudioProperties::channels(AudioChannels::Stereo),
    DigitalAudioProperties::volume(ChipVolume::maximum()),
};

constexpr auto kFmPlan = assembled(kInterrupts, kFmOnly, kAudio);
constexpr auto kDabPlan = assembled(kInterrupts, kDabOnly, kAudio);

/// The codes of a line as the front end properties take them.
// uses-cert: stamp GOLD 589D-0119-408A-F808
FrontEndCalibration calibrationOf(const VaractorLine& line) noexcept
{
    return FrontEndCalibration::of(
        std::bit_cast<std::uint16_t>(line.codes().slope),
        std::bit_cast<std::uint16_t>(line.codes().intercept));
}

}  // namespace

// uses-cert: stamp GOLD 1095-CCB0-C302-814F
std::span<const Property> PostBootPlan::forBand(Band band) noexcept
{
    if (band == Band::Fm) {
        return kFmPlan;
    }
    return kDabPlan;
}

// uses-cert: stamp GOLD 768A-8FF9-FAF0-8E47
Property PostBootPlan::sent(Band band, const Property& planned,
                           const VaractorLine& dab) noexcept
{
    const bool frontEnd = planned.id() == PropertyId::FrontEndSlope ||
                          planned.id() == PropertyId::FrontEndIntercept;
    if (band != Band::Dab || !frontEnd) {
        return planned;
    }
    const FrontEndCalibration line = calibrationOf(dab);
    return planned.id() == PropertyId::FrontEndSlope
               ? FrontEndProperties::slope(line)
               : FrontEndProperties::intercept(line);
}

}  // namespace radio
