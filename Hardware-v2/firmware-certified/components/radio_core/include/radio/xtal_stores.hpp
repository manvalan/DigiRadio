// uses-cert: stamp-file GOLD E607-2F59-7468-086B
/// @file
/// The two places where a calibration may be kept.
#pragma once

#include <expected>

#include "radio/crystal_types.hpp"
#include "radio/xtal_error.hpp"
#include "radio/xtal_record.hpp"

namespace radio {

/// The record of this firmware, which can be written.
// uses-cert: stamp GOLD 4644-EE01-871F-46A6
class IXtalStore {
public:
    /// Lets the concrete store release its resources.
    virtual ~IXtalStore() = default;

    /// What the record holds now.
    [[nodiscard]] virtual RecordRead read() const noexcept = 0;

    /// Replaces the record. SaveFailed when it could not be made durable.
    [[nodiscard]] virtual std::expected<void, XtalError> save(
        const PowerUpParams& params) noexcept = 0;

    /// Removes the record; a missing one is not a failure. SaveFailed when
    /// it could not be removed.
    [[nodiscard]] virtual std::expected<void, XtalError> erase() noexcept = 0;
};

/// The legacy v2 record of the EEPROM, which is never written.
// uses-cert: stamp GOLD 7BB6-A466-1718-E4D0
class ILegacyXtalRecord {
public:
    /// Lets the concrete record release its resources.
    virtual ~ILegacyXtalRecord() = default;

    /// What the record holds now.
    [[nodiscard]] virtual RecordRead read() const noexcept = 0;
};

}  // namespace radio
