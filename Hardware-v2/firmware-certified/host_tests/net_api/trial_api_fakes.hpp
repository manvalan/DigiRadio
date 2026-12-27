// uses-cert: stamp-file GOLD 80DF-DE8D-C5AA-34F7
/// @file
/// A trial port for the tests of the trial routes.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "api/trial_boot_control.hpp"
#include "api/trial_control.hpp"

namespace trial_api_test {

/// A trial port that fails every operation with the fault it holds.
// uses-cert: stamp GOLD E55B-6409-4A75-F73C
class RefusingTrial final : public api::ITrialControl {
public:
    /// Fails with this fault.
    // uses-cert: stamp GOLD 9FD5-7256-73D2-3F5E
    explicit RefusingTrial(api::TrialFault fault) : fault_(fault) {}

    /// Fails.
    // uses-cert: stamp GOLD B773-27E3-C8EE-A831
    std::expected<api::TrialProperty, api::TrialFault> read(
        std::uint16_t) override
    {
        return std::unexpected(fault_);
    }

    /// Fails.
    // uses-cert: stamp GOLD 4D0F-50A5-ADA7-97C1
    std::expected<api::TrialWrite, api::TrialFault> write(
        api::TrialProperty) override
    {
        return std::unexpected(fault_);
    }

    /// Fails.
    // uses-cert: stamp GOLD AAC9-1D75-BD62-CC5E
    std::expected<std::int16_t, api::TrialFault> testRssi() override
    {
        return std::unexpected(fault_);
    }

    /// Fails.
    // uses-cert: stamp GOLD E65D-A06E-A490-43A9
    std::expected<void, api::TrialFault> factory() override
    {
        return std::unexpected(fault_);
    }

    /// An empty state.
    // uses-cert: stamp GOLD 16E6-4A1B-12B0-23AB
    api::PropertyTrialState state() const override { return {}; }

    /// Fails.
    // uses-cert: stamp GOLD 713F-1F47-4993-C0AA
    std::expected<api::TrialSignal, api::TrialFault> signal() override
    {
        return std::unexpected(fault_);
    }

private:
    api::TrialFault fault_;
};

/// A trial of POWER_UP and of the injection that keeps what it is told.
// uses-cert: stamp GOLD 207F-9388-407A-C5D9
class FakeTrialBoot final : public api::ITrialBoot {
public:
    /// What powerUp() answers.
    api::TrialPowerUpView view{};
    /// The values adopted last.
    std::optional<api::TrialPowerUpValues> adopted{};
    /// The injection chosen.
    api::TrialInjectionMode mode = api::TrialInjectionMode::Automatic;
    /// Times clear() ran.
    int clears = 0;
    /// What adopt() answers.
    std::expected<void, api::TrialPowerUpRefusal> adoption{};

    /// The view.
    // uses-cert: stamp GOLD F810-D093-C5AA-4DC0
    api::TrialPowerUpView powerUp() const override { return view; }

    /// Keeps the values when adoption says so.
    // uses-cert: stamp GOLD 7095-C1FC-C3A9-10DC
    std::expected<void, api::TrialPowerUpRefusal> adopt(
        const api::TrialPowerUpValues& values) override
    {
        if (adoption) {
            adopted = values;
        }
        return adoption;
    }

    /// The injection chosen.
    // uses-cert: stamp GOLD B2C8-9562-FA94-5820
    api::TrialInjectionMode injection() const override { return mode; }

    /// Keeps the injection.
    // uses-cert: stamp GOLD E325-822A-6991-0B4B
    void choose(api::TrialInjectionMode chosen) override { mode = chosen; }

    /// Counts.
    // uses-cert: stamp GOLD 9F21-41C2-154D-9EF7
    void clear() override { ++clears; }
};

}  // namespace trial_api_test
