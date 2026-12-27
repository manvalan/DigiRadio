// uses-cert: stamp-file GOLD 6D2E-5806-DCC5-506A
/// @file
/// The POWER_UP and injection port of the HTTP layer over the trial objects
/// of the radio. Only the trial image builds it.
#pragma once

#include "api/trial_boot_control.hpp"
#include "radio/trial_radio.hpp"

namespace radio_api {

/// The trial objects of the radio the adapter drives.
// uses-cert: stamp GOLD D4C8-182C-C2F8-5214
struct TrialBootParts {
    /// POWER_UP of the next analog power-on.
    radio::TrialPowerUp& powerUp;
    /// The injection of the DAB tunes.
    radio::TrialInjection& injection;
};

/// Implements api::ITrialBoot directly on the trial objects, which are safe
/// for any task: nothing goes through the queue of the radio.
// uses-cert: stamp GOLD 538D-A6E9-713A-254A
class TrialBootAdapter final : public api::ITrialBoot {
public:
    /// The parts must outlive the adapter.
    explicit TrialBootAdapter(const TrialBootParts& parts) noexcept;

    [[nodiscard]] api::TrialPowerUpView powerUp() const override;
    [[nodiscard]] std::expected<void, api::TrialPowerUpRefusal> adopt(
        const api::TrialPowerUpValues& values) override;
    [[nodiscard]] api::TrialInjectionMode injection() const override;
    void choose(api::TrialInjectionMode mode) override;
    void clear() override;

private:
    TrialBootParts parts_;
};

}  // namespace radio_api
