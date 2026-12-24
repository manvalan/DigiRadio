// uses-cert: stamp-file GOLD B81D-8815-D0B3-0864
/// @file
/// The band switch.

#include "radio/band_switch.hpp"

#include "radio/image_store_header.hpp"

namespace radio {

namespace {

/// The name of a band in the health.
/// Whether the store holds an image that can be loaded.
// uses-cert: stamp GOLD 9DC9-A812-1F1E-029E
bool isLoadable(const StoreReport& store, BlobId id) noexcept
{
    return store.images[static_cast<std::size_t>(id)].verdict ==
           ImageVerdict::Good;
}

}  // namespace

// uses-cert: stamp GOLD 62EF-4562-A8FF-E24C
BandSwitch::BandSwitch(BootLoader& loader,
                       RadioTuners& tuners,
                       HealthBox& box) noexcept
    : loader_(loader), tuners_(tuners), box_(box)
{
}

// uses-cert: stamp GOLD 39A3-A456-1262-928A
RadioStatus BandSwitch::ensure(Band band)
{
    if (loader_.state().isBooted(band)) {
        return {};
    }
    asked_ = band;
    return checkStore(band).and_then([&] {
        tuners_.forget();
        plan_ = PlanState::NotSent;
        box_.noteBooting();
        return loader_.boot(band);
    });
}

// uses-cert: stamp GOLD 5F6A-E622-1865-A889
RadioStatus BandSwitch::ensureDabPlan()
{
    return ensure(Band::Dab).and_then([&] { return sendPlan(); });
}

// uses-cert: stamp GOLD 31FD-E97D-71B0-1D25
RadioStatus BandSwitch::shutdown()
{
    asked_.reset();
    plan_ = PlanState::NotSent;
    tuners_.forget();
    return loader_.shutdown();
}

// uses-cert: stamp GOLD 0477-7698-3A82-D91F
RadioBoot BandSwitch::chip() const noexcept
{
    const BootState state = loader_.state();
    RadioBoot chip{.band = asked_};
    if (state.phase() == BootPhase::Booted) {
        chip.run = ChipRun::Booted;
        chip.band = state.isBooted(Band::Fm) ? Band::Fm : Band::Dab;
    }
    if (chip.band.has_value()) {
        chip.duration = loader_.report().duration;
    }
    return chip;
}

// uses-cert: stamp GOLD 0431-2147-3F60-6346
RadioStatus BandSwitch::sendPlan()
{
    if (plan_ == PlanState::Sent) {
        return {};
    }
    const RadioStatus sent = tuners_.dab().setFrequencyList();
    plan_ = sent.has_value() ? PlanState::Sent : PlanState::NotSent;
    return sent;
}

// uses-cert: stamp GOLD 11AE-7567-F626-92BC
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
