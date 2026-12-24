// uses-cert: stamp-file GOLD FDFA-A33F-1F91-DB85
/// @file
/// Sample, leave the wide modes, reset, wake.
#include "storage/u3_recovery.hpp"

#include <expected>
#include <span>

#include "storage/u3_recovery_constants.hpp"

namespace storage {
namespace {

/// DO with one pull, once it has settled.
// uses-cert: stamp GOLD 8E85-8F4A-47D7-D8B4
core::PinLevel pulled(IU3BitBang& pins, MisoPull pull)
{
    pins.pullMiso(pull);
    pins.delay(kPullWait);
    return pins.readMiso();
}

/// DO while U3 is deselected; leaves no pull behind.
// uses-cert: stamp GOLD 6CF3-BD7F-3CC5-3C47
DoSample sampleIdle(IU3BitBang& pins)
{
    const core::PinLevel down = pulled(pins, MisoPull::Down);
    const core::PinLevel up = pulled(pins, MisoPull::Up);
    pins.pullMiso(MisoPull::None);
    return {down, up};
}

/// One frame between two edges of CS.
// uses-cert: stamp GOLD 4A6F-4A78-3915-61DF
void sendFrame(IU3BitBang& pins, std::span<const std::uint8_t> frame)
{
    pins.setCs(core::PinLevel::Low);
    for (const std::uint8_t byte : frame) {
        pins.clockOut(byte);
    }
    pins.setCs(core::PinLevel::High);
}

/// FF FF with DO high too; IO2 and IO3 sit on their pull-ups.
// uses-cert: stamp GOLD 638D-BCF8-2039-50A1
void leaveWideModes(IU3BitBang& pins)
{
    pins.driveMiso(core::PinLevel::High);
    sendFrame(pins, kExitModeFrame);
    pins.releaseMiso();
    pins.delay(kDeselectWait);
}

}  // namespace

// uses-cert: stamp GOLD C5A0-CB77-25ED-284D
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
