// uses-cert: stamp-file GOLD 56CE-E7A4-CBBF-4DC1
/// @file
/// A fake of the enhancement controls of the sound.
#pragma once

#include <expected>
#include <optional>
#include <utility>
#include <vector>

#include "api/enhancement_control.hpp"
#include "fake_outcome.hpp"

namespace api_test {

/// Keeps every change and fails with the failure the test chose.
// uses-cert: stamp GOLD 2231-3238-9A59-2C33
class FakeEnhancementControl final : public api::IEnhancementControl {
public:
    /// Failure every change answers, when set.
    std::optional<api::PortFailure> failure;
    /// The levels asked.
    std::vector<std::pair<api::EnhanceKind, api::EnhanceLevel>> levels;
    /// The beeps asked.
    std::vector<api::BeepState> beeps;
    /// Resets asked.
    int resets = 0;

    /// Notes a level.
    // uses-cert: stamp GOLD 5BF5-F938-2D71-082F
    [[nodiscard]] std::expected<void, api::PortFailure> setLevel(
        api::EnhanceKind kind, api::EnhanceLevel level) override
    {
        levels.emplace_back(kind, level);
        return outcomeOf(failure);
    }

    /// Notes a beep.
    // uses-cert: stamp GOLD F211-AE6F-AD50-F669
    [[nodiscard]] std::expected<void, api::PortFailure> setBeep(
        api::BeepState state) override
    {
        beeps.push_back(state);
        return outcomeOf(failure);
    }

    /// Notes a reset.
    // uses-cert: stamp GOLD D707-470F-C794-FBB1
    [[nodiscard]] std::expected<void, api::PortFailure> resetProfile()
        override
    {
        ++resets;
        return outcomeOf(failure);
    }
};

}  // namespace api_test
