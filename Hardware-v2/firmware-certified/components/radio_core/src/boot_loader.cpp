// uses-cert: stamp-file GOLD 9170-508C-03A2-B676
/// @file
/// Boot of the Si4684.

#include "radio/boot_loader.hpp"

#include "boot_sequence.hpp"
#include "radio/image_verifier.hpp"

namespace radio {

namespace {

/// True when there is a fallback and it asks for one more boot.
// uses-cert: stamp GOLD 1992-AD16-33CE-CC96
bool triesAgain(IPowerUpFallback* fallback, RadioError error) noexcept
{
    return fallback != nullptr && fallback->fallBack(error);
}

}  // namespace

// uses-cert: stamp GOLD ED7C-E54F-52D5-7CB5
BootLoader::BootLoader(const BootPorts& ports,
                       const BootImages& images,
                       const IPowerUpSource& source) noexcept
    : ports_(ports), images_(images), source_(source)
{
}

// uses-cert: stamp GOLD 9C72-C8F4-3F63-7822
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
    RadioStatus outcome = run(band);
    if (!outcome && triesAgain(ports_.fallback, outcome.error())) {
        outcome = run(band);
    }
    conclude(band, outcome);
    return outcome;
}

// uses-cert: stamp GOLD 3E02-FF65-14C3-D2AA
RadioStatus BootLoader::shutdown()
{
    state_ = BootState{};
    if (!ports_.rstb.setOutput(kRstbAsserted)) {
        return std::unexpected(RadioError::Gpio);
    }
    return {};
}

// uses-cert: stamp GOLD 8D74-5336-9D8A-C6E5
BootState BootLoader::state() const noexcept
{
    return state_;
}

// uses-cert: stamp GOLD 91B6-2636-F27E-F46D
const BootReport& BootLoader::report() const noexcept
{
    return report_;
}

// uses-cert: stamp GOLD E66E-58A0-656D-00F8
RadioStatus BootLoader::checkImages(Band band)
{
    return ImageVerifier::verify(images_.patch, scratch_).and_then([&] {
        return ImageVerifier::verify(images_.application(band), scratch_);
    });
}

// uses-cert: stamp GOLD 51AA-4F30-14D2-1D16
void BootLoader::refuse(RadioError error) noexcept
{
    if (state_.phase() != BootPhase::Booted) {
        state_ = BootState::failed(error);
    }
}

// uses-cert: stamp GOLD 6782-C2F5-1D53-F6C5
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

// uses-cert: stamp GOLD F9FD-1E8D-60AC-E872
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

// uses-cert: stamp GOLD 57AB-82CD-DF1E-ED07
RadioStatus BootLoader::configure(const RunningApplication& running,
                                  const BootDeadline& deadline)
{
    const RadioStatus outcome = ports_.setup.apply(running, deadline);
    report_.rejectedProperty = ports_.setup.failedProperty();
    return outcome;
}

// uses-cert: stamp GOLD 626E-AB83-84A1-BE52
RadioStatus BootLoader::identify(BootSequence& steps)
{
    const auto info = steps.identify();
    if (!info) {
        return std::unexpected(info.error());
    }
    report_.partInfo = *info;
    return {};
}

// uses-cert: stamp GOLD 6ED0-B948-C3FA-6764
RadioStatus BootLoader::loadFirmware(BootSequence& steps, Band band)
{
    const auto patchPiece = std::span(scratch_).first(kPatchChunkBytes);
    return steps.load(images_.patch, patchPiece).and_then([&] {
        steps.settlePatch();
        return steps.load(images_.application(band), scratch_);
    });
}

}  // namespace radio
