// uses-cert: stamp-file GOLD 9D8C-47FF-2E49-4F48
/// @file
/// Boot of the Si4684.

#include "radio/boot_loader.hpp"

#include "boot_sequence.hpp"
#include "radio/image_verifier.hpp"

namespace radio {

// uses-cert: stamp GOLD 0896-C411-93DA-8B46
BootLoader::BootLoader(const BootPorts& ports,
                       const BootImages& images,
                       const IPowerUpSource& source) noexcept
    : ports_(ports), images_(images), source_(source)
{
}

// uses-cert: stamp GOLD 682C-8C3E-F338-E922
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

// uses-cert: stamp GOLD E020-C032-CEE6-BCD5
RadioStatus BootLoader::shutdown()
{
    state_ = BootState{};
    if (!ports_.rstb.setOutput(kRstbAsserted)) {
        return std::unexpected(RadioError::Gpio);
    }
    return {};
}

// uses-cert: stamp GOLD 2BEB-3052-9527-46FC
BootState BootLoader::state() const noexcept
{
    return state_;
}

// uses-cert: stamp GOLD D399-E66B-B7F5-D181
const BootReport& BootLoader::report() const noexcept
{
    return report_;
}

// uses-cert: stamp GOLD A647-F52B-06B1-E5FF
RadioStatus BootLoader::checkImages(Band band)
{
    return ImageVerifier::verify(images_.patch, scratch_).and_then([&] {
        return ImageVerifier::verify(images_.application(band), scratch_);
    });
}

// uses-cert: stamp GOLD 4117-C6F8-0294-50F8
void BootLoader::refuse(RadioError error) noexcept
{
    if (state_.phase() != BootPhase::Booted) {
        state_ = BootState::failed(error);
    }
}

// uses-cert: stamp GOLD E046-9451-EF44-4093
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

// uses-cert: stamp GOLD 2571-B5E3-9E25-8119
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
    report_.duration = deadline.elapsed();
    return outcome;
}

// uses-cert: stamp GOLD 4E32-3E8A-092E-71D2
RadioStatus BootLoader::configure(const RunningApplication& running,
                                  const BootDeadline& deadline)
{
    const RadioStatus outcome = ports_.setup.apply(running, deadline);
    report_.rejectedProperty = ports_.setup.failedProperty();
    return outcome;
}

// uses-cert: stamp GOLD 6775-CB9C-83DE-A819
RadioStatus BootLoader::identify(BootSequence& steps)
{
    const auto info = steps.identify();
    if (!info) {
        return std::unexpected(info.error());
    }
    report_.partInfo = *info;
    return {};
}

// uses-cert: stamp GOLD 1BD6-B9BD-BEF6-111A
RadioStatus BootLoader::loadFirmware(BootSequence& steps, Band band)
{
    const auto patchPiece = std::span(scratch_).first(kPatchChunkBytes);
    return steps.load(images_.patch, patchPiece).and_then([&] {
        steps.settlePatch();
        return steps.load(images_.application(band), scratch_);
    });
}

}  // namespace radio
