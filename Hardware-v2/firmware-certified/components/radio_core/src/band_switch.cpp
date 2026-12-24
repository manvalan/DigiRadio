// uses-cert: stamp-file GOLD 486D-5DF0-D9E6-D7A6
/// @file
/// The band switch.

#include "radio/band_switch.hpp"

#include "radio/image_store_header.hpp"

namespace radio {

namespace {

/// The name of a band in the health.
/// Whether the store holds an image that can be loaded.
// uses-cert: stamp GOLD D74E-7E5A-F24E-96F2
bool isLoadable(const StoreReport& store, BlobId id) noexcept
{
    return store.images[static_cast<std::size_t>(id)].verdict ==
           ImageVerdict::Good;
}

}  // namespace

// uses-cert: stamp GOLD 002B-3C60-3D29-D2A4
BandSwitch::BandSwitch(BootLoader& loader,
                       RadioTuners& tuners,
                       HealthBox& box,
                       ChosenImages& images) noexcept
    : loader_(loader), tuners_(tuners), box_(box), images_(images)
{
}

// uses-cert: stamp GOLD 2479-94FB-7E67-AA65
RadioStatus BandSwitch::ensure(Band band)
{
    if (loader_.state().isBooted(band)) {
        return {};
    }
    asked_ = band;
    box_.noteImages(images_.choose());
    return checkStore(band).and_then([&] { return bootChosen(band); });
}

// uses-cert: stamp GOLD 5740-C65B-A47D-05BA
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

// uses-cert: stamp GOLD 1D53-B41D-3936-0653
RadioStatus BandSwitch::ensureDabPlan()
{
    return ensure(Band::Dab).and_then([&] { return sendPlan(); });
}

// uses-cert: stamp GOLD 0B28-E438-37BB-9819
RadioStatus BandSwitch::shutdown()
{
    asked_.reset();
    plan_ = PlanState::NotSent;
    tuners_.forget();
    return loader_.shutdown();
}

// uses-cert: stamp GOLD 1D0A-2BD5-6DEF-D099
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

// uses-cert: stamp GOLD 6AD9-E1A4-AFEB-1DB2
RadioStatus BandSwitch::sendPlan()
{
    if (plan_ == PlanState::Sent) {
        return {};
    }
    const RadioStatus sent = tuners_.dab().setFrequencyList();
    plan_ = sent.has_value() ? PlanState::Sent : PlanState::NotSent;
    return sent;
}

// uses-cert: stamp GOLD ECA2-EC90-2D7F-192F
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
