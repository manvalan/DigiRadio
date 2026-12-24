// uses-cert: stamp-file GOLD 242C-BF0D-59DB-9204
/// @file
/// A store of the settings of following that the test reads and breaks.
#pragma once

#include <expected>
#include <optional>

#include "radio/af_settings.hpp"

namespace radio_test {

// uses-cert: stamp GOLD A9DE-76BD-FF3F-D9B4
class FakeAfStore final : public radio::IAfSettingsStore {
public:
    // uses-cert: stamp GOLD A41E-ECE8-5CA0-14CB
    [[nodiscard]] std::optional<radio::AfSettingsNow> load() const override
    {
        return kept;
    }

    // uses-cert: stamp GOLD 9AEB-34BC-F2B4-58A4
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
