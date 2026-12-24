// uses-cert: stamp-file GOLD 16FB-6D1F-10AD-A29A
/// @file
/// The two crystal records in memory.
#pragma once

#include <optional>

#include "radio/xtal_stores.hpp"

namespace radio_test {

/// The NVS record.
// uses-cert: stamp GOLD 1F9F-33FD-BEE8-8E51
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
    // uses-cert: stamp GOLD 311B-7DED-05E1-36D9
    [[nodiscard]] radio::RecordRead read() const noexcept override
    {
        return held;
    }

    /// See the interface.
    // uses-cert: stamp GOLD CDD8-6B67-6EE0-B780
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
// uses-cert: stamp GOLD A322-C5F5-ABCE-EA99
class FakeLegacyXtal final : public radio::ILegacyXtalRecord {
public:
    /// What the next read returns.
    radio::RecordRead held =
        radio::RecordRead::failed(radio::RecordState::Absent);

    /// See the interface.
    // uses-cert: stamp GOLD 3123-9BA8-BE5F-0BAA
    [[nodiscard]] radio::RecordRead read() const noexcept override
    {
        return held;
    }
};

}  // namespace radio_test
