// uses-cert: stamp-file GOLD 584B-F4C1-B4F4-3BEA
/// @file
/// Boot of the Si4684.

#include "radio/boot_loader.hpp"

#include "boot_sequence.hpp"
#include "radio/image_verifier.hpp"

namespace radio {

// uses-cert: stamp GOLD AAD7-1BE1-D249-DFF3
BootLoader::BootLoader(const BootPorts& ports,
                       const BootImages& images,
                       const PowerUpParams& params) noexcept
    : ports_(ports), images_(images), params_(params)
{
}

// uses-cert: stamp GOLD F348-F193-5909-790A
RadioStatus BootLoader::boot(Band band)
{
    if (state_.isBooted(band)) {
        return {};
    }
    const RadioStatus checked = checkImages(band);
    if (!checked) {
        refuse(checked.error());
        return checked;
    }
    const RadioStatus outcome = run(band);
    conclude(band, outcome);
    return outcome;
}

// uses-cert: stamp GOLD 4C07-FB67-B68E-DAFA
const BootState& BootLoader::state() const noexcept
{
    return state_;
}

// uses-cert: stamp GOLD 4B7B-2B8F-898B-7911
const BootReport& BootLoader::report() const noexcept
{
    return report_;
}

// uses-cert: stamp GOLD 83DC-C049-B860-6A9D
RadioStatus BootLoader::checkImages(Band band)
{
    return ImageVerifier::verify(images_.patch, scratch_).and_then([&] {
        return ImageVerifier::verify(images_.application(band), scratch_);
    });
}

// uses-cert: stamp GOLD 4BB1-1941-A769-495C
void BootLoader::refuse(RadioError error) noexcept
{
    if (state_.phase() != BootPhase::Booted) {
        state_ = BootState::failed(error);
    }
}

// uses-cert: stamp GOLD CB77-B6AE-BEEC-227F
void BootLoader::conclude(Band band, const RadioStatus& outcome)
{
    if (outcome) {
        state_ = BootState::booted(band);
        return;
    }
    // The first error is the one to report: a reset line that also fails
    // here changes nothing for the caller.
    static_cast<void>(ports_.rstb.setOutput(kRstbAsserted));
    state_ = BootState::failed(outcome.error());
}

// uses-cert: stamp GOLD 7CCD-88F9-AB27-7967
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
            .and_then([&] {
                return steps.start(band).transform(
                    [](const RunningApplication&) {});
            });
    report_.durationMs = deadline.elapsedMs();
    return outcome;
}

// uses-cert: stamp GOLD F4C7-EB76-1D49-8C8C
RadioStatus BootLoader::identify(BootSequence& steps)
{
    const auto info = steps.identify();
    if (!info) {
        return std::unexpected(info.error());
    }
    report_.partInfo = *info;
    return {};
}

// uses-cert: stamp GOLD CD32-2BB3-7A67-8D07
RadioStatus BootLoader::loadFirmware(BootSequence& steps, Band band)
{
    return steps.load(images_.patch, scratch_).and_then([&] {
        steps.settlePatch();
        return steps.load(images_.application(band), scratch_);
    });
}

}  // namespace radio
