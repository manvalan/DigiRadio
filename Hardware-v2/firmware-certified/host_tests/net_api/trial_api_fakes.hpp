// uses-cert: stamp-file GOLD A699-8072-C9CD-D721
/// @file
/// A trial port for the tests of the trial routes.
#pragma once

#include <cstdint>
#include <expected>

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

}  // namespace trial_api_test
