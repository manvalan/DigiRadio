// uses-cert: stamp-file GOLD F17C-8830-3F26-5012
/// @file
/// A store of the settings of following that the test reads and breaks.
#pragma once

#include <expected>
#include <optional>

#include "radio/af_settings.hpp"

namespace radio_test {

// uses-cert: stamp GOLD 0659-180D-905E-3173
class FakeAfStore final : public radio::IAfSettingsStore {
public:
    // uses-cert: stamp GOLD AECC-046B-907E-EB01
    [[nodiscard]] std::optional<radio::AfSettingsNow> load() const override
    {
        return kept;
    }

    // uses-cert: stamp GOLD 9D1B-D2CE-682E-767D
    [[nodiscard]] std::expected<void, radio::AfStoreError> save(
        const radio::AfSettingsNow& settings) override
    {
        if (broken) {
            return std::unexpected(radio::AfStoreError::WriteFailed);
        }
        kept = settings;
        return {};
    }

    std::optional<radio::AfSettingsNow> kept{};
    bool broken = false;
};

}  // namespace radio_test
