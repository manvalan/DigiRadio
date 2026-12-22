// uses-cert: stamp-file GOLD 8307-6317-48CA-09A4
/// @file
/// The two crystal records in memory.
#pragma once

#include <optional>

#include "radio/xtal_stores.hpp"

namespace radio_test {

/// The NVS record.
// uses-cert: stamp GOLD C3AA-A59D-832E-7C8B
class FakeXtalStore final : public radio::IXtalStore {
public:
    /// What the next read returns.
    radio::RecordRead held =
        radio::RecordRead::failed(radio::RecordState::Absent);
    /// The values of the last save.
    std::optional<radio::PowerUpParams> saved;
    /// The save fails from now on.
    std::optional<radio::XtalError> saveError;

    /// See the interface.
    // uses-cert: stamp GOLD 324D-301C-6BA4-569C
    [[nodiscard]] radio::RecordRead read() const noexcept override
    {
        return held;
    }

    /// See the interface.
    // uses-cert: stamp GOLD E22F-8558-C9D9-CCD5
    [[nodiscard]] std::expected<void, radio::XtalError> save(
        const radio::PowerUpParams& params) noexcept override
    {
        if (saveError) {
            return std::unexpected(*saveError);
        }
        saved = params;
        held = radio::RecordRead::valid(params);
        return {};
    }
};

/// The EEPROM record.
// uses-cert: stamp GOLD 12D2-6928-0885-910D
class FakeLegacyXtal final : public radio::ILegacyXtalRecord {
public:
    /// What the next read returns.
    radio::RecordRead held =
        radio::RecordRead::failed(radio::RecordState::Absent);

    /// See the interface.
    // uses-cert: stamp GOLD 39AB-DB75-0AC1-5E52
    [[nodiscard]] radio::RecordRead read() const noexcept override
    {
        return held;
    }
};

}  // namespace radio_test
