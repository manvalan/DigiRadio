// uses-cert: stamp-file GOLD 3484-FB77-D81C-4B89
/// @file
/// The band switch.

#include "radio/band_switch.hpp"

#include "radio/image_store_header.hpp"

namespace radio {

namespace {

/// The name of a band in the health.
// uses-cert: stamp GOLD 9D53-0770-C187-D7C9
RadioBand healthBand(Band band) noexcept
{
    return band == Band::Fm ? RadioBand::Fm : RadioBand::Dab;
}

/// Whether the store holds an image that can be loaded.
// uses-cert: stamp GOLD DC4E-7D46-67FC-05AC
bool isLoadable(const StoreReport& store, BlobId id) noexcept
{
    return store.images[static_cast<std::size_t>(id)].ok;
}

}  // namespace

// uses-cert: stamp GOLD CFDD-DD32-2000-22F3
BandSwitch::BandSwitch(BootLoader& loader,
                       RadioTuners& tuners,
                       HealthBox& box) noexcept
    : loader_(loader), tuners_(tuners), box_(box)
{
}

// uses-cert: stamp GOLD FA9D-6012-0088-581A
RadioStatus BandSwitch::ensure(Band band)
{
    if (loader_.state().isBooted(band)) {
        return {};
    }
    asked_ = healthBand(band);
    return checkStore(band).and_then([&] {
        tuners_.forget();
        planSent_ = false;
        box_.noteBooting();
        return loader_.boot(band);
    });
}

// uses-cert: stamp GOLD CE25-EDE4-1D38-B717
RadioStatus BandSwitch::ensureDabPlan()
{
    return ensure(Band::Dab).and_then([&] { return sendPlan(); });
}

// uses-cert: stamp GOLD C4FF-1872-69BC-AB3B
RadioStatus BandSwitch::shutdown()
{
    asked_ = RadioBand::None;
    planSent_ = false;
    tuners_.forget();
    return loader_.shutdown();
}

// uses-cert: stamp GOLD 60B0-7BAD-F731-4B1B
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

// uses-cert: stamp GOLD AEB6-5FAB-A693-3C12
RadioStatus BandSwitch::sendPlan()
{
    if (planSent_) {
        return {};
    }
    const RadioStatus sent = tuners_.dab().setFrequencyList();
    planSent_ = sent.has_value();
    return sent;
}

// uses-cert: stamp GOLD 5777-E9AE-D4C5-859B
RadioStatus BandSwitch::checkStore(Band band) const noexcept
{
    const StoreReport& store = box_.storeReport();
    if (store.state == StoreState::Absent) {
        return std::unexpected(RadioError::ImageMissing);
    }
    const BlobId image = band == Band::Fm ? BlobId::FmImage : BlobId::DabImage;
    if (!isLoadable(store, BlobId::RomPatch) || !isLoadable(store, image)) {
        return std::unexpected(RadioError::ImageCorrupt);
    }
    return {};
}

}  // namespace radio
