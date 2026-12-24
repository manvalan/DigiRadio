// uses-cert: stamp-file GOLD 0895-2201-89C7-B368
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
// uses-cert: stamp GOLD 2D6D-CA7A-4D67-2829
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
    // uses-cert: stamp GOLD 136A-4C0A-3D19-1EC0
    [[nodiscard]] std::expected<void, api::PortFailure> setLevel(
        api::EnhanceKind kind, api::EnhanceLevel level) override
    {
        levels.emplace_back(kind, level);
        return outcomeOf(failure);
    }

    /// Notes a beep.
    // uses-cert: stamp GOLD EEA8-399A-4072-E14D
    [[nodiscard]] std::expected<void, api::PortFailure> setBeep(
        api::BeepState state) override
    {
        beeps.push_back(state);
        return outcomeOf(failure);
    }

    /// Notes a reset.
    // uses-cert: stamp GOLD DF32-BD70-37B0-1E58
    [[nodiscard]] std::expected<void, api::PortFailure> resetProfile()
        override
    {
        ++resets;
        return outcomeOf(failure);
    }
};

}  // namespace api_test
