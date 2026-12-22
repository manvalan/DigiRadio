// uses-cert: stamp-file GOLD 6BE1-8062-B17F-C973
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
// uses-cert: stamp GOLD 5D5D-0BC6-C590-AB3D
class FakeSoundPresets final : public api::ISoundPresets {
public:
    /// Failure every call answers, when set.
    std::optional<api::PortFailure> failure;
    /// Bank answered.
    api::PresetBankView stored;
    /// Writes asked, one line each.
    std::vector<std::string> writes;

    /// The set bank.
    // uses-cert: stamp GOLD 9C4E-FDEF-5F12-E109
    [[nodiscard]] std::expected<api::PresetBankView, api::PortFailure> bank()
        const override
    {
        return answerOf(failure, stored);
    }

    /// Records the recall.
    // uses-cert: stamp GOLD 99C5-4E8C-1664-A18A
    [[nodiscard]] std::expected<void, api::PortFailure> apply(
        api::SoundPresetId id) override
    {
        return record("apply " + text(id));
    }

    /// Records the save.
    // uses-cert: stamp GOLD 71B8-6670-39F4-6E30
    [[nodiscard]] std::expected<void, api::PortFailure> save(
        api::UserPresetSlot slot, const api::PresetName& name) override
    {
        return record("save " + std::to_string(slot.value()) + " " +
                      name.text());
    }

    /// Records the erase.
    // uses-cert: stamp GOLD 899E-9B80-B6C3-E4C2
    [[nodiscard]] std::expected<void, api::PortFailure> erase(
        api::UserPresetSlot slot) override
    {
        return record("erase " + std::to_string(slot.value()));
    }

    /// Records the defaults.
    // uses-cert: stamp GOLD DFCE-1E86-2FC0-A14A
    [[nodiscard]] std::expected<void, api::PortFailure> setDefaults(
        const api::PresetDefaults& defaults) override
    {
        return record("defaults " + textOf(defaults.radio) + " " +
                      textOf(defaults.stream));
    }

private:
    // uses-cert: stamp GOLD 39DA-55A4-C204-4DC8
    static std::string text(api::SoundPresetId id)
    {
        return std::to_string(id.value());
    }

    // uses-cert: stamp GOLD F8E7-E61D-3155-CB96
    static std::string textOf(std::optional<api::SoundPresetId> id)
    {
        return id ? text(*id) : "none";
    }

    // uses-cert: stamp GOLD D44F-4808-A2DB-795D
    std::expected<void, api::PortFailure> record(const std::string& line)
    {
        writes.push_back(line);
        return outcomeOf(failure);
    }
};

}  // namespace api_test
