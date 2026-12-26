// uses-cert: stamp-file GOLD 4606-5B43-89AD-CA80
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

// uses-cert: stamp GOLD 9E66-F011-59A2-4BDF
BandSwitch::BandSwitch(BootLoader& loader,
                       RadioTuners& tuners,
                       HealthBox& box,
                       ChosenImages& images) noexcept
    : loader_(loader), tuners_(tuners), box_(box), images_(images)
{
}

// uses-cert: stamp GOLD 23B5-815F-F7AA-92D1
RadioStatus BandSwitch::ensure(Band band)
{
    if (loader_.state().isBooted(band)) {
        return {};
    }
    asked_ = band;
    box_.noteImages(images_.choose());
    return checkStore(band).and_then([&] { return bootChosen(band); });
}

// uses-cert: stamp GOLD 5796-D2BD-BDEF-3DE9
RadioStatus BandSwitch::bootChosen(Band band)
{
    tuners_.forget();
    plan_ = PlanState::NotSent;
    box_.noteBooting();
    const RadioStatus booted = loader_.boot(band);
    if (booted.has_value() || !images_.fallBack(booted.error())) {
        return booted;
    }
    box_.noteImages(images_.report());
    return checkStore(band).and_then([&] { return loader_.boot(band); });
}

// uses-cert: stamp GOLD 63D0-1367-B2BB-A343
RadioStatus BandSwitch::ensureDabPlan()
{
    return ensure(Band::Dab).and_then([&] { return sendPlan(); });
}

// uses-cert: stamp GOLD 0D0B-AB99-CB6D-7D42
RadioStatus BandSwitch::shutdown()
{
    asked_.reset();
    plan_ = PlanState::NotSent;
    tuners_.forget();
    return loader_.shutdown();
}

// uses-cert: stamp GOLD B75F-A586-8926-ABE2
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

// uses-cert: stamp GOLD B480-BAE3-A1EB-3E98
RadioStatus BandSwitch::sendPlan()
{
    if (plan_ == PlanState::Sent) {
        return {};
    }
    const RadioStatus sent = tuners_.dab().setFrequencyList();
    plan_ = sent.has_value() ? PlanState::Sent : PlanState::NotSent;
    return sent;
}

// uses-cert: stamp GOLD FABB-0DC8-9097-60F1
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
