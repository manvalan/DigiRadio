// uses-cert: stamp-file GOLD 75C2-F449-7389-4C34
/// @file
/// Sample, leave the wide modes, reset, wake.
#include "storage/u3_recovery.hpp"

#include <expected>
#include <span>

#include "storage/u3_recovery_constants.hpp"

namespace storage {
namespace {

/// DO with one pull, once it has settled.
// uses-cert: stamp GOLD D49E-D78C-85D8-B857
core::PinLevel pulled(IU3BitBang& pins, MisoPull pull)
{
    pins.pullMiso(pull);
    pins.delay(kPullWait);
    return pins.readMiso();
}

/// DO while U3 is deselected; leaves no pull behind.
// uses-cert: stamp GOLD 73E9-0D2A-C1FF-9A65
DoSample sampleIdle(IU3BitBang& pins)
{
    const core::PinLevel down = pulled(pins, MisoPull::Down);
    const core::PinLevel up = pulled(pins, MisoPull::Up);
    pins.pullMiso(MisoPull::None);
    return {down, up};
}

/// One frame between two edges of CS.
// uses-cert: stamp GOLD 1A39-0275-3ECB-0EAB
void sendFrame(IU3BitBang& pins, std::span<const std::uint8_t> frame)
{
    pins.setCs(core::PinLevel::Low);
    for (const std::uint8_t byte : frame) {
        pins.clockOut(byte);
    }
    pins.setCs(core::PinLevel::High);
}

/// FF FF with DO high too; IO2 and IO3 sit on their pull-ups.
// uses-cert: stamp GOLD 290A-C4DB-2230-F6C7
void leaveWideModes(IU3BitBang& pins)
{
    pins.driveMiso(core::PinLevel::High);
    sendFrame(pins, kExitModeFrame);
    pins.releaseMiso();
    pins.delay(kDeselectWait);
}

}  // namespace

// uses-cert: stamp GOLD D6D1-05DA-6B84-DE9E
platform::PlatformResult<DoSample> recoverU3(IU3BitBang& pins)
{
    if (const auto claimed = pins.claim(); !claimed) {
        return std::unexpected{claimed.error()};
    }
    pins.delay(kClaimWait);
    const DoSample idle = sampleIdle(pins);
    leaveWideModes(pins);
    for (const U3Command& command : kRecoveryCommands) {
        sendFrame(pins, {&command.opcode, 1});
        pins.delay(command.wait);
    }
    return idle;
}

}  // namespace storage
