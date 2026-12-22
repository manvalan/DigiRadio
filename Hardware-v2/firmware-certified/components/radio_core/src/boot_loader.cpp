// uses-cert: stamp-file GOLD 1EDD-8956-B6E8-07E3
/// @file
/// Boot of the Si4684.

#include "radio/boot_loader.hpp"

#include "boot_sequence.hpp"
#include "radio/image_verifier.hpp"

namespace radio {

// uses-cert: stamp GOLD 29F1-9082-C6E2-9424
BootLoader::BootLoader(const BootPorts& ports,
                       const BootImages& images,
                       const IPowerUpSource& source) noexcept
    : ports_(ports), images_(images), source_(source)
{
}

// uses-cert: stamp GOLD 40B1-F8B7-21F3-D0DC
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

// uses-cert: stamp GOLD 68F1-8A56-F2EB-D3B8
RadioStatus BootLoader::shutdown()
{
    state_ = BootState{};
    if (!ports_.rstb.setOutput(kRstbAsserted)) {
        return std::unexpected(RadioError::Gpio);
    }
    return {};
}

// uses-cert: stamp GOLD C14A-FD71-585E-4E74
BootState BootLoader::state() const noexcept
{
    return state_;
}

// uses-cert: stamp GOLD 7785-5DBD-5DB2-F36E
const BootReport& BootLoader::report() const noexcept
{
    return report_;
}

// uses-cert: stamp GOLD CE9F-6816-754C-3B97
RadioStatus BootLoader::checkImages(Band band)
{
    return ImageVerifier::verify(images_.patch, scratch_).and_then([&] {
        return ImageVerifier::verify(images_.application(band), scratch_);
    });
}

// uses-cert: stamp GOLD CDFF-BEDE-17F3-6022
void BootLoader::refuse(RadioError error) noexcept
{
    if (state_.phase() != BootPhase::Booted) {
        state_ = BootState::failed(error);
    }
}

// uses-cert: stamp GOLD DF54-FC42-BAAD-25AB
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

// uses-cert: stamp GOLD 35AB-121D-64B4-D084
RadioStatus BootLoader::run(Band band)
{
    state_ = BootState::booting();
    report_ = BootReport{};
    const BootDeadline deadline(ports_.clock);
    BootSequence steps(ports_, deadline);
    const RadioStatus outcome =
        steps.reset()
            .and_then([&] { return steps.powerUp(source_.powerUp()); })
            .and_then([&] { return identify(steps); })
            .and_then([&] { return loadFirmware(steps, band); })
            .and_then([&] { return steps.start(band); })
            .and_then([&](const RunningApplication& running) {
                return configure(running, deadline);
            });
    report_.durationMs = deadline.elapsedMs();
    return outcome;
}

// uses-cert: stamp GOLD EAD0-8DB2-894A-2EAF
RadioStatus BootLoader::configure(const RunningApplication& running,
                                  const BootDeadline& deadline)
{
    const RadioStatus outcome = ports_.setup.apply(running, deadline);
    report_.rejectedProperty = ports_.setup.failedProperty();
    return outcome;
}

// uses-cert: stamp GOLD 51A3-3BDC-0C42-5537
RadioStatus BootLoader::identify(BootSequence& steps)
{
    const auto info = steps.identify();
    if (!info) {
        return std::unexpected(info.error());
    }
    report_.partInfo = *info;
    return {};
}

// uses-cert: stamp GOLD 6870-AD84-C3AF-29C4
RadioStatus BootLoader::loadFirmware(BootSequence& steps, Band band)
{
    const auto patchPiece = std::span(scratch_).first(kPatchChunkBytes);
    return steps.load(images_.patch, patchPiece).and_then([&] {
        steps.settlePatch();
        return steps.load(images_.application(band), scratch_);
    });
}

}  // namespace radio
