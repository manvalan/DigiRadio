// uses-cert: stamp-file GOLD 172D-124A-1B8D-EA22
/// @file
/// Boot of the Si4684.

#include "radio/boot_loader.hpp"

#include "boot_sequence.hpp"
#include "radio/image_verifier.hpp"

namespace radio {

// uses-cert: stamp GOLD C21B-3DEA-8736-C849
BootLoader::BootLoader(const BootPorts& ports,
                       const BootImages& images,
                       const PowerUpParams& params) noexcept
    : ports_(ports), images_(images), params_(params)
{
}

// uses-cert: stamp GOLD 9F9A-7D8C-CFDB-B0EE
RadioStatus BootLoader::boot(Band band)
{
    const RadioStatus outcome =
        checkImages(band).and_then([&] { return run(band); });
    state_ = outcome ? BootState::booted(band)
                     : BootState::failed(outcome.error());
    return outcome;
}

// uses-cert: stamp GOLD 7DE5-16BF-B4DB-45A7
const BootState& BootLoader::state() const noexcept
{
    return state_;
}

// uses-cert: stamp GOLD D2EF-7487-2622-6734
const BootReport& BootLoader::report() const noexcept
{
    return report_;
}

// uses-cert: stamp GOLD C67F-FFD8-C538-3BEB
RadioStatus BootLoader::checkImages(Band band)
{
    return ImageVerifier::verify(images_.patch, scratch_).and_then([&] {
        return ImageVerifier::verify(images_.application(band), scratch_);
    });
}

// uses-cert: stamp GOLD 3055-32A3-C9FC-4CC0
RadioStatus BootLoader::run(Band band)
{
    state_ = BootState::booting();
    report_ = BootReport{};
    const BootDeadline deadline(ports_.clock);
    BootSequence steps(ports_, deadline);
    const RadioStatus outcome =
        steps.reset()
            .and_then([&] { return steps.powerUp(params_); })
            .and_then([&] { return identify(steps); })
            .and_then([&] { return loadFirmware(steps, band); })
            .and_then([&] { return steps.start(band); });
    report_.durationMs = deadline.elapsedMs();
    return outcome;
}

// uses-cert: stamp GOLD BDA0-20FB-5047-0F1C
RadioStatus BootLoader::identify(BootSequence& steps)
{
    const auto info = steps.identify();
    if (!info) {
        return std::unexpected(info.error());
    }
    report_.partInfo = *info;
    return {};
}

// uses-cert: stamp GOLD 6D0A-432B-A31C-A749
RadioStatus BootLoader::loadFirmware(BootSequence& steps, Band band)
{
    return steps.load(images_.patch, scratch_).and_then([&] {
        steps.settlePatch();
        return steps.load(images_.application(band), scratch_);
    });
}

}  // namespace radio
