// uses-cert: stamp-file GOLD 2D49-4236-9406-6779
/// @file
/// A fake of the sound presets.
#pragma once

#include <expected>
#include <optional>
#include <string>
#include <vector>

#include "api/sound_presets.hpp"
#include "fake_answer.hpp"
#include "fake_outcome.hpp"

namespace api_test {

/// Answers the bank the test set and records every write as a line.
// uses-cert: stamp GOLD 6482-2D77-6DAB-3DE0
class FakeSoundPresets final : public api::ISoundPresets {
public:
    /// Failure every call answers, when set.
    std::optional<api::PortFailure> failure;
    /// Bank answered.
    api::PresetBankView stored;
    /// Writes asked, one line each.
    std::vector<std::string> writes;

    /// The set bank.
    // uses-cert: stamp GOLD F4F6-3529-F0A0-66E4
    [[nodiscard]] std::expected<api::PresetBankView, api::PortFailure> bank()
        const override
    {
        return answerOf(failure, stored);
    }

    /// Records the recall.
    // uses-cert: stamp GOLD F13E-7AAA-B708-CB3C
    [[nodiscard]] std::expected<void, api::PortFailure> apply(
        api::SoundPresetId id) override
    {
        return record("apply " + text(id));
    }

    /// Records the save.
    // uses-cert: stamp GOLD D303-C152-CD30-934D
    [[nodiscard]] std::expected<void, api::PortFailure> save(
        api::UserPresetSlot slot, const api::PresetName& name) override
    {
        return record("save " + std::to_string(slot.value()) + " " +
                      name.text());
    }

    /// Records the erase.
    // uses-cert: stamp GOLD 2C90-D131-37A5-ACBA
    [[nodiscard]] std::expected<void, api::PortFailure> erase(
        api::UserPresetSlot slot) override
    {
        return record("erase " + std::to_string(slot.value()));
    }

    /// Records the defaults.
    // uses-cert: stamp GOLD 39F1-11FB-99BF-B2A2
    [[nodiscard]] std::expected<void, api::PortFailure> setDefaults(
        const api::PresetDefaults& defaults) override
    {
        return record("defaults " + textOf(defaults.radio) + " " +
                      textOf(defaults.stream));
    }

private:
    // uses-cert: stamp GOLD 2872-17D4-0175-EB7A
    static std::string text(api::SoundPresetId id)
    {
        return std::to_string(id.value());
    }

    // uses-cert: stamp GOLD 9272-DD1C-757A-58B8
    static std::string textOf(std::optional<api::SoundPresetId> id)
    {
        return id ? text(*id) : "none";
    }

    // uses-cert: stamp GOLD FE51-AF9C-F8B4-04A4
    std::expected<void, api::PortFailure> record(const std::string& line)
    {
        writes.push_back(line);
        return outcomeOf(failure);
    }
};

}  // namespace api_test
