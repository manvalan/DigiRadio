// uses-cert: stamp-file GOLD 7EC8-48FB-BE09-84FE
/// @file
/// Fakes of the app, reset, GPIO and restart seams of the boot-shell tests.
/// Each keeps what the test set and what the shell asked, in its own fields.
#pragma once

#include <cstdint>
#include <vector>

#include "boot_shell/esp_app_api.hpp"
#include "boot_shell/esp_gpio_api.hpp"
#include "boot_shell/esp_values.hpp"
#include "boot_shell/esp_reset_api.hpp"
#include "boot_shell/esp_restart_api.hpp"
#include "shell_test_constants.hpp"

namespace boot_shell_test {

/// Reset seam that reports the reset code the test set.
// uses-cert: stamp GOLD C285-B5DD-B543-373A
class FakeEspResetApi final : public boot_shell::IEspResetApi {
public:
    /// Reports the given raw reset code from now on.
    void setCauseCode(boot_shell::EspCode code) noexcept;

    /// Raw reset code of the last reset, as the test set it.
    [[nodiscard]] boot_shell::EspCode resetCauseCode() const override;

private:
    boot_shell::EspCode code_ = boot_shell::kEspOk;
};

/// App seam that reports the image digest the test set.
// uses-cert: stamp GOLD A7B2-961E-B5DB-A3E2
class FakeEspAppApi final : public boot_shell::IEspAppApi {
public:
    /// Reports the given digest from now on, as after an update.
    void setImageDigest(const core::Sha256Digest& digest) noexcept;

    /// Digest of the running image, as the test set it.
    [[nodiscard]] core::Sha256Digest runningImageDigest() const override;

private:
    core::Sha256Digest digest_ = kImageDigest;
};

/// What the tests set and read on the fake GPIO seam.
// uses-cert: stamp GOLD 01B7-B9C7-0302-EC31
struct GpioState {
    /// Result code of the configuration call.
    boot_shell::EspCode configureResult = boot_shell::kEspOk;

    /// Level the pin reads.
    std::uint8_t level = 1;

    /// Number of configuration calls made so far.
    int configureCalls = 0;

    /// Pin of the last configuration call.
    std::uint8_t lastPin = 0;
};

/// GPIO seam with one pin, configured and read according to its state.
// uses-cert: stamp GOLD CA97-5F33-4C31-6976
class FakeEspGpioApi final : public boot_shell::IEspGpioApi {
public:
    /// Everything the tests set and read on this fake.
    GpioState state;

    /// Configures the pin as an input with the pull-up enabled.
    [[nodiscard]] boot_shell::EspResult<void> configureInputPullUp(
        std::uint8_t pin) override;

    /// Level of the pin at the moment of the read.
    [[nodiscard]] std::uint8_t readLevel(std::uint8_t pin) const override;

};

/// Restart seam that records each delay it was asked for, without rebooting.
// uses-cert: stamp GOLD 1BFC-A045-5F91-90EC
class FakeEspRestartApi final : public boot_shell::IEspDeferredRestart {
public:
    /// Records the delay and does not reboot.
    void restartAfter(core::Delay<core::ms> delay) override;

    /// Every delay requested, in order.
    [[nodiscard]] const std::vector<core::Delay<core::ms>>& delays()
        const noexcept;

    /// Scheduled once a delay has been asked for.
    [[nodiscard]] boot::RestartState state() const noexcept override;

private:
    std::vector<core::Delay<core::ms>> delays_;
};

}  // namespace boot_shell_test
