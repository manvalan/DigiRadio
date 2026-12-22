// uses-cert: stamp-file GOLD A37C-184F-ABF2-DF49
/// @file
/// Implementation of the reset, GPIO and restart fakes of the boot tests.
#include "fake_esp_board.hpp"

#include <cstdint>
#include <vector>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_result.hpp"

namespace boot_shell_test {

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

// uses-cert: stamp GOLD 70D8-5254-39DF-9536
void FakeEspRestartApi::restartAfter(std::uint32_t delayMs)
{
    delays_.push_back(delayMs);
}

// uses-cert: stamp GOLD 329A-89C3-2A8C-5F50
const std::vector<std::uint32_t>& FakeEspRestartApi::delays() const noexcept
{
    return delays_;
}

// uses-cert: stamp GOLD 3B80-EAD6-D14F-A0CC
boot::RestartState FakeEspRestartApi::state() const noexcept
{
    return delays_.empty() ? boot::RestartState::Idle
                           : boot::RestartState::Scheduled;
}

}  // namespace boot_shell_test
