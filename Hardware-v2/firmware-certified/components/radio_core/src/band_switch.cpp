// uses-cert: stamp-file GOLD 61DE-7836-B75C-3CB0
/// @file
/// The band switch.

#include "radio/band_switch.hpp"

namespace radio {

namespace {

/// The name of a band in the health.
// uses-cert: stamp GOLD 9D53-0770-C187-D7C9
RadioBand healthBand(Band band) noexcept
{
    return band == Band::Fm ? RadioBand::Fm : RadioBand::Dab;
}

}  // namespace

// uses-cert: stamp GOLD 5CB3-CFF6-7294-28AA
BandSwitch::BandSwitch(BootLoader& loader,
                       RadioTuners& tuners,
                       StoreState store) noexcept
    : loader_(loader), tuners_(tuners), store_(store)
{
}

// uses-cert: stamp GOLD AD6C-63A8-699B-1764
RadioStatus BandSwitch::ensure(Band band)
{
    if (loader_.state().isBooted(band)) {
        return {};
    }
    asked_ = healthBand(band);
    return checkStore().and_then([&] {
        tuners_.forget();
        return loader_.boot(band);
    });
}

// uses-cert: stamp GOLD 107A-CD2F-66C3-13AA
RadioStatus BandSwitch::shutdown()
{
    asked_ = RadioBand::None;
    tuners_.forget();
    return loader_.shutdown();
}

// uses-cert: stamp GOLD 29DE-FED7-0078-F0F8
RadioBoot BandSwitch::chip() const noexcept
{
    const BootState state = loader_.state();
    RadioBoot chip{.band = asked_};
    chip.booted = state.phase() == BootPhase::Booted;
    if (chip.booted) {
        chip.band = state.isBooted(Band::Fm) ? RadioBand::Fm : RadioBand::Dab;
    }
    if (chip.band != RadioBand::None) {
        chip.durationMs =
            static_cast<std::uint32_t>(loader_.report().durationMs);
    }
    return chip;
}

// uses-cert: stamp GOLD 9D9E-C846-DA0D-F17D
RadioStatus BandSwitch::checkStore() const noexcept
{
    if (store_ == StoreState::Absent) {
        return std::unexpected(RadioError::ImageMissing);
    }
    if (store_ == StoreState::CrcBad) {
        return std::unexpected(RadioError::ImageCorrupt);
    }
    return {};
}

}  // namespace radio
