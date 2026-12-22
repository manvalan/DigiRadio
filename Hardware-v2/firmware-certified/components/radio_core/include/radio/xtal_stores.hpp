// uses-cert: stamp-file GOLD F6D4-D4BA-F5B2-55ED
/// @file
/// The two places where a calibration may be kept.
#pragma once

#include <expected>

#include "radio/crystal_types.hpp"
#include "radio/xtal_error.hpp"
#include "radio/xtal_record.hpp"

namespace radio {

/// The record of this firmware, which can be written.
// uses-cert: stamp GOLD D14A-9AB5-58AD-A565
class IXtalStore {
public:
    /// Lets the concrete store release its resources.
    virtual ~IXtalStore() = default;

    /// What the record holds now.
    [[nodiscard]] virtual RecordRead read() const noexcept = 0;

    /// Replaces the record. SaveFailed when it could not be made durable.
    [[nodiscard]] virtual std::expected<void, XtalError> save(
        const PowerUpParams& params) noexcept = 0;
};

/// The legacy v2 record of the EEPROM, which is never written.
// uses-cert: stamp GOLD 0CF0-1323-E6FE-0ED2
class ILegacyXtalRecord {
public:
    /// Lets the concrete record release its resources.
    virtual ~ILegacyXtalRecord() = default;

    /// What the record holds now.
    [[nodiscard]] virtual RecordRead read() const noexcept = 0;
};

}  // namespace radio
