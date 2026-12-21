// uses-cert: stamp-file GOLD F27F-D4E5-6C02-FE4B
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

// uses-cert: stamp GOLD 8C32-B703-8271-7315
BandSwitch::BandSwitch(BootLoader& loader,
                       RadioTuners& tuners,
                       const StoreReport& store) noexcept
    : loader_(loader), tuners_(tuners), store_(store)
{
}

// uses-cert: stamp GOLD 1FEE-688B-501D-D18E
RadioStatus BandSwitch::ensure(Band band)
{
    if (loader_.state().isBooted(band)) {
        return {};
    }
    asked_ = healthBand(band);
    return checkStore(band).and_then([&] {
        tuners_.forget();
        planSent_ = false;
        return loader_.boot(band);
    });
}

// uses-cert: stamp GOLD C658-8C6D-479A-7D06
RadioStatus BandSwitch::ensureDabPlan()
{
    return ensure(Band::Dab).and_then([&] { return sendPlan(); });
}

// uses-cert: stamp GOLD AAD1-A456-205E-A4E2
RadioStatus BandSwitch::shutdown()
{
    asked_ = RadioBand::None;
    planSent_ = false;
    tuners_.forget();
    return loader_.shutdown();
}

// uses-cert: stamp GOLD 66A5-217A-CF94-6EE7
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

// uses-cert: stamp GOLD 9A57-3E7A-1973-5405
RadioStatus BandSwitch::sendPlan()
{
    if (planSent_) {
        return {};
    }
    const RadioStatus sent = tuners_.dab().setFrequencyList();
    planSent_ = sent.has_value();
    return sent;
}

// uses-cert: stamp GOLD 92B8-B497-A7F1-CFB5
RadioStatus BandSwitch::checkStore(Band band) const noexcept
{
    if (store_.state == StoreState::Absent) {
        return std::unexpected(RadioError::ImageMissing);
    }
    const BlobId image = band == Band::Fm ? BlobId::FmImage : BlobId::DabImage;
    if (!isLoadable(store_, BlobId::RomPatch) ||
        !isLoadable(store_, image)) {
        return std::unexpected(RadioError::ImageCorrupt);
    }
    return {};
}

}  // namespace radio
