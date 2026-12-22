// uses-cert: stamp-file GOLD BAEA-86D0-7F90-9D04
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

// uses-cert: stamp GOLD B1C0-871A-3A1A-DD4E
BandSwitch::BandSwitch(BootLoader& loader,
                       RadioTuners& tuners,
                       HealthBox& box) noexcept
    : loader_(loader), tuners_(tuners), box_(box)
{
}

// uses-cert: stamp GOLD 88FC-174B-45B4-BD72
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

// uses-cert: stamp GOLD CE7A-131E-A90D-3873
RadioStatus BandSwitch::ensureDabPlan()
{
    return ensure(Band::Dab).and_then([&] { return sendPlan(); });
}

// uses-cert: stamp GOLD BF7A-E231-0054-CDCB
RadioStatus BandSwitch::shutdown()
{
    asked_.reset();
    plan_ = PlanState::NotSent;
    tuners_.forget();
    return loader_.shutdown();
}

// uses-cert: stamp GOLD 1E49-9F4B-01B9-4677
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

// uses-cert: stamp GOLD 3755-8D76-0CED-FF6F
RadioStatus BandSwitch::sendPlan()
{
    if (plan_ == PlanState::Sent) {
        return {};
    }
    const RadioStatus sent = tuners_.dab().setFrequencyList();
    plan_ = sent.has_value() ? PlanState::Sent : PlanState::NotSent;
    return sent;
}

// uses-cert: stamp GOLD E1EA-FA8F-4619-5138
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
