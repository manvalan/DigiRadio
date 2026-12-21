// uses-cert: stamp-file GOLD 1D50-B40B-4215-25BB
/// @file
/// Boot of the Si4684.

#include "radio/boot_loader.hpp"

#include "boot_sequence.hpp"
#include "radio/image_verifier.hpp"

namespace radio {

// uses-cert: stamp GOLD 445F-D901-E687-E9B4
BootLoader::BootLoader(const BootPorts& ports,
                       const BootImages& images,
                       const PowerUpParams& params) noexcept
    : ports_(ports), images_(images), params_(params)
{
}

// uses-cert: stamp GOLD 2FEB-828C-39E1-7CA2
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

// uses-cert: stamp GOLD 1181-9247-719A-1F6E
RadioStatus BootLoader::shutdown()
{
    state_ = BootState{};
    if (!ports_.rstb.setOutput(kRstbAsserted)) {
        return std::unexpected(RadioError::Gpio);
    }
    return {};
}

// uses-cert: stamp GOLD 6BF9-03A2-A663-4415
BootState BootLoader::state() const noexcept
{
    return state_;
}

// uses-cert: stamp GOLD 9976-5F2D-1EF6-0FD8
const BootReport& BootLoader::report() const noexcept
{
    return report_;
}

// uses-cert: stamp GOLD 7BA3-2627-6242-7EB6
RadioStatus BootLoader::checkImages(Band band)
{
    return ImageVerifier::verify(images_.patch, scratch_).and_then([&] {
        return ImageVerifier::verify(images_.application(band), scratch_);
    });
}

// uses-cert: stamp GOLD E803-D8AF-3CEA-265A
void BootLoader::refuse(RadioError error) noexcept
{
    if (state_.phase() != BootPhase::Booted) {
        state_ = BootState::failed(error);
    }
}

// uses-cert: stamp GOLD 128F-C39C-D2CB-CE52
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

// uses-cert: stamp GOLD 26C6-674E-1932-166F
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
            .and_then([&] { return steps.start(band); })
            .and_then([&](const RunningApplication& running) {
                return configure(running, deadline);
            });
    report_.durationMs = deadline.elapsedMs();
    return outcome;
}

// uses-cert: stamp GOLD 94A3-E2E9-2E8B-FA78
RadioStatus BootLoader::configure(const RunningApplication& running,
                                  const BootDeadline& deadline)
{
    const RadioStatus outcome = ports_.setup.apply(running, deadline);
    report_.rejectedProperty = ports_.setup.failedProperty();
    return outcome;
}

// uses-cert: stamp GOLD 99F4-BCFE-CA6E-86DF
RadioStatus BootLoader::identify(BootSequence& steps)
{
    const auto info = steps.identify();
    if (!info) {
        return std::unexpected(info.error());
    }
    report_.partInfo = *info;
    return {};
}

// uses-cert: stamp GOLD D64F-6BB7-43F0-3323
RadioStatus BootLoader::loadFirmware(BootSequence& steps, Band band)
{
    const auto patchPiece = std::span(scratch_).first(kPatchChunkBytes);
    return steps.load(images_.patch, patchPiece).and_then([&] {
        steps.settlePatch();
        return steps.load(images_.application(band), scratch_);
    });
}

}  // namespace radio
