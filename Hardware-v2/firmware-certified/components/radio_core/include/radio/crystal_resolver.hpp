// uses-cert: stamp-file GOLD 8853-D666-15F6-F1B9
/// @file
/// Which crystal values the radio starts with.
#pragma once

#include <cstdint>

#include "radio/crystal_types.hpp"
#include "radio/xtal_record.hpp"
#include "radio/xtal_stores.hpp"

namespace radio {

/// Where the values in use come from.
enum class CrystalOrigin : std::uint8_t {
    /// The NVS record of this firmware.
    Nvs,
    /// The legacy record of the EEPROM.
    Eeprom,
    /// The factory values.
    Default,
};

/// The values in use and what the two records held.
// uses-cert: stamp GOLD 2C68-1F88-80B3-6969
struct ResolvedCrystal {
    /// The values.
    PowerUpParams params;
    /// Where they come from.
    CrystalOrigin origin;
    /// State of the NVS record.
    RecordState nvs;
    /// State of the EEPROM record.
    RecordState eeprom;
};

/// Chooses the values: a valid NVS record, else a valid EEPROM record, else
/// the factory ones. It only reads.
// uses-cert: stamp GOLD 681D-7E27-0BBE-22A8
class CrystalResolver {
public:
    /// Both must outlive the resolver.
    CrystalResolver(const IXtalStore& store,
                    const ILegacyXtalRecord& legacy) noexcept;

    /// The values to start with.
    [[nodiscard]] ResolvedCrystal resolve() const noexcept;

    /// The values without the NVS record, as after its erase: a valid
    /// EEPROM record, else the factory ones. The NVS reads Absent.
    [[nodiscard]] ResolvedCrystal fallback() const noexcept;

private:
    const IXtalStore& store_;
    const ILegacyXtalRecord& legacy_;
};

}  // namespace radio
