// uses-cert: stamp-file GOLD 74EB-C68A-CFDE-2F48
/// @file
/// Boot of the Si4684.

#include "radio/boot_loader.hpp"

#include "boot_sequence.hpp"
#include "radio/image_verifier.hpp"

namespace radio {

// uses-cert: stamp GOLD 37CC-FE3E-C791-F6C6
BootLoader::BootLoader(const BootPorts& ports,
                       const BootImages& images,
                       const PowerUpParams& params) noexcept
    : ports_(ports), images_(images), params_(params)
{
}

// uses-cert: stamp GOLD 9823-E1E5-2352-20B0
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

// uses-cert: stamp GOLD 18D7-B69A-DC23-9BEB
const BootState& BootLoader::state() const noexcept
{
    return state_;
}

// uses-cert: stamp GOLD FFB6-5E00-0B33-F41A
const BootReport& BootLoader::report() const noexcept
{
    return report_;
}

// uses-cert: stamp GOLD 0352-90D9-DDB0-6F7E
RadioStatus BootLoader::checkImages(Band band)
{
    return ImageVerifier::verify(images_.patch, scratch_).and_then([&] {
        return ImageVerifier::verify(images_.application(band), scratch_);
    });
}

// uses-cert: stamp GOLD 7A38-F8B0-C5D2-FDC8
void BootLoader::refuse(RadioError error) noexcept
{
    if (state_.phase() != BootPhase::Booted) {
        state_ = BootState::failed(error);
    }
}

// uses-cert: stamp GOLD 4C23-88ED-EF2B-58D9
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

// uses-cert: stamp GOLD 2444-D3D2-B5E7-1EF2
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

// uses-cert: stamp GOLD E2E8-5A0A-62BF-94E4
RadioStatus BootLoader::configure(const RunningApplication& running,
                                  const BootDeadline& deadline)
{
    const RadioStatus outcome = ports_.setup.apply(running, deadline);
    report_.rejectedProperty = ports_.setup.failedProperty();
    return outcome;
}

// uses-cert: stamp GOLD DC09-52FE-495C-D4A1
RadioStatus BootLoader::identify(BootSequence& steps)
{
    const auto info = steps.identify();
    if (!info) {
        return std::unexpected(info.error());
    }
    report_.partInfo = *info;
    return {};
}

// uses-cert: stamp GOLD 14CC-4D27-AF96-0E16
RadioStatus BootLoader::loadFirmware(BootSequence& steps, Band band)
{
    return steps.load(images_.patch, scratch_).and_then([&] {
        steps.settlePatch();
        return steps.load(images_.application(band), scratch_);
    });
}

}  // namespace radio
