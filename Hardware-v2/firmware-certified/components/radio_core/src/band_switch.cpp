// uses-cert: stamp-file GOLD 910B-3214-D7E2-C837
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

// uses-cert: stamp GOLD 4229-690E-10D9-0E55
BandSwitch::BandSwitch(BootLoader& loader,
                       RadioTuners& tuners,
                       StoreState store) noexcept
    : loader_(loader), tuners_(tuners), store_(store)
{
}

// uses-cert: stamp GOLD 3EAC-53CA-5E36-83B8
RadioStatus BandSwitch::ensure(Band band)
{
    if (loader_.state().isBooted(band)) {
        return {};
    }
    asked_ = healthBand(band);
    return checkStore().and_then([&] {
        tuners_.forget();
        planSent_ = false;
        return loader_.boot(band);
    });
}

// uses-cert: stamp GOLD FBB1-2FA5-ED8E-10CB
RadioStatus BandSwitch::ensureDabPlan()
{
    return ensure(Band::Dab).and_then([&] { return sendPlan(); });
}

// uses-cert: stamp GOLD 5B66-CEA0-193F-C670
RadioStatus BandSwitch::shutdown()
{
    asked_ = RadioBand::None;
    planSent_ = false;
    tuners_.forget();
    return loader_.shutdown();
}

// uses-cert: stamp GOLD 8C91-CD12-4EE8-E85C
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

// uses-cert: stamp GOLD 1479-7061-ABD2-21D5
RadioStatus BandSwitch::sendPlan()
{
    if (planSent_) {
        return {};
    }
    const RadioStatus sent = tuners_.dab().setFrequencyList();
    planSent_ = sent.has_value();
    return sent;
}

// uses-cert: stamp GOLD F20D-B8A1-A13E-DD1A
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
