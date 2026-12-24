// uses-cert: stamp-file GOLD 5656-DAA6-44D1-C2AB
/// @file
/// Implementation of the app, reset, GPIO and restart fakes of the boot tests.
#include "fake_esp_board.hpp"

#include <cstdint>
#include <vector>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_result.hpp"

namespace boot_shell_test {

// uses-cert: stamp GOLD 75E5-354B-8B79-DA60
void FakeEspAppApi::setImageDigest(const core::Sha256Digest& digest) noexcept
{
    digest_ = digest;
}

// uses-cert: stamp GOLD 0B08-35F4-DB95-70E2
core::Sha256Digest FakeEspAppApi::runningImageDigest() const
{
    return digest_;
}

// uses-cert: stamp GOLD F657-9398-B0A8-CF68
void FakeEspResetApi::setCauseCode(boot_shell::EspCode code) noexcept
{
    code_ = code;
}

// uses-cert: stamp GOLD 7A91-EE94-B62F-57A5
boot_shell::EspCode FakeEspResetApi::resetCauseCode() const
{
    return code_;
}

// uses-cert: stamp GOLD DDF4-222B-182F-A447
boot_shell::EspResult<void> FakeEspGpioApi::configureInputPullUp(
    std::uint8_t pin)
{
    ++state.configureCalls;
    state.lastPin = pin;
    return boot_shell::statusOf(state.configureResult);
}

// uses-cert: stamp GOLD 9DEF-66A0-F081-9C6E
std::uint8_t FakeEspGpioApi::readLevel(std::uint8_t pin) const
{
    static_cast<void>(pin);
    return state.level;
}

// uses-cert: stamp GOLD DFA7-55E2-5E52-8A84
void FakeEspRestartApi::restartAfter(core::Delay<core::ms> delay)
{
    delays_.push_back(delay);
}

// uses-cert: stamp GOLD F793-7F4D-46E3-7C22
const std::vector<core::Delay<core::ms>>& FakeEspRestartApi::delays()
    const noexcept
{
    return delays_;
}

// uses-cert: stamp GOLD F62C-0BCA-982B-2413
boot::RestartState FakeEspRestartApi::state() const noexcept
{
    return delays_.empty() ? boot::RestartState::Idle
                           : boot::RestartState::Scheduled;
}

}  // namespace boot_shell_test
