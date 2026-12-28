// uses-cert: stamp-file GOLD 39A6-B44C-616C-DDA4
/// @file
/// The two crystal records in memory.
#pragma once

#include <optional>

#include "radio/xtal_stores.hpp"

namespace radio_test {

/// The NVS record.
// uses-cert: stamp GOLD F855-BF53-1A6C-A313
class FakeXtalStore final : public radio::IXtalStore {
public:
    /// What the next read returns.
    radio::RecordRead held =
        radio::RecordRead::failed(radio::RecordState::Absent);
    /// The values of the last save.
    std::optional<radio::PowerUpParams> saved;
    /// The save and the erase fail from now on.
    std::optional<radio::XtalError> saveError;
    /// Erases so far.
    std::size_t erases = 0;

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

    /// See the interface.
    // uses-cert: stamp GOLD 4462-AFD9-484A-D1D1
    [[nodiscard]] std::expected<void, radio::XtalError> erase() noexcept
        override
    {
        if (saveError) {
            return std::unexpected(*saveError);
        }
        ++erases;
        held = radio::RecordRead::failed(radio::RecordState::Absent);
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
