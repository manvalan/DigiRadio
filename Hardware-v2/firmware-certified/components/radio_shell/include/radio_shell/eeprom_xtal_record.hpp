// uses-cert: stamp-file GOLD 421B-3DA9-56C8-11F5
/// @file
/// The legacy crystal record of the EEPROM U1, read only.
#pragma once

#include "radio/xtal_stores.hpp"
#include "storage/eeprom24.hpp"

namespace radio_shell {

/// Six bytes from address 0x02. It only ever calls Eeprom24::read.
// uses-cert: stamp GOLD 8454-010A-84FC-84A2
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
