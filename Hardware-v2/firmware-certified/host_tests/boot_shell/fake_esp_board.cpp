// uses-cert: stamp-file GOLD 5F78-D7FB-0464-04A2
/// @file
/// Implementation of the app, reset, GPIO and restart fakes of the boot tests.
#include "fake_esp_board.hpp"

#include <cstdint>
#include <vector>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_result.hpp"

namespace boot_shell_test {

// uses-cert: stamp GOLD AB3B-DA0E-FB32-D110
void FakeEspAppApi::setImageDigest(const core::Sha256Digest& digest) noexcept
{
    digest_ = digest;
}

// uses-cert: stamp GOLD 5090-39C7-8B22-49BC
core::Sha256Digest FakeEspAppApi::runningImageDigest() const
{
    return digest_;
}

// uses-cert: stamp GOLD BB0F-4221-FCFE-A879
void FakeEspResetApi::setCauseCode(boot_shell::EspCode code) noexcept
{
    code_ = code;
}

// uses-cert: stamp GOLD F763-FB23-2DD7-8271
boot_shell::EspCode FakeEspResetApi::resetCauseCode() const
{
    return code_;
}

// uses-cert: stamp GOLD B647-9816-3623-7BF6
boot_shell::EspResult<void> FakeEspGpioApi::configureInputPullUp(
    std::uint8_t pin)
{
    ++state.configureCalls;
    state.lastPin = pin;
    return boot_shell::statusOf(state.configureResult);
}

// uses-cert: stamp GOLD FB7E-5DD1-B387-1920
std::uint8_t FakeEspGpioApi::readLevel(std::uint8_t pin) const
{
    static_cast<void>(pin);
    return state.level;
}

// uses-cert: stamp GOLD A0F6-43D3-E333-2BF2
void FakeEspRestartApi::restartAfter(core::Delay<core::ms> delay)
{
    delays_.push_back(delay);
}

// uses-cert: stamp GOLD 6412-49AD-447F-5D14
const std::vector<core::Delay<core::ms>>& FakeEspRestartApi::delays()
    const noexcept
{
    return delays_;
}

}  // namespace boot_shell_test
