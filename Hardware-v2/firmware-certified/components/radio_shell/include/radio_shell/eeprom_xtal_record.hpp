// uses-cert: stamp-file GOLD 8820-C537-9184-AB0B
/// @file
/// The legacy crystal record of the EEPROM U1, read only.
#pragma once

#include "radio/xtal_stores.hpp"
#include "storage/eeprom24.hpp"

namespace radio_shell {

/// Six bytes from address 0x02. It only ever calls Eeprom24::read.
// uses-cert: stamp GOLD 6DC0-2274-80FA-9C0F
class EepromXtalRecord final : public radio::ILegacyXtalRecord {
public:
    /// The driver must outlive the record.
    explicit EepromXtalRecord(storage::Eeprom24& eeprom) noexcept;

    /// See the interface. Unreadable when the bus fails.
    [[nodiscard]] radio::RecordRead read() const noexcept override;

private:
    storage::Eeprom24& eeprom_;
};

}  // namespace radio_shell
