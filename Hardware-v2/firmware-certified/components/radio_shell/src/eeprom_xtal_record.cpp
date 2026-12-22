// uses-cert: stamp-file GOLD FB1B-633A-A605-31CA
/// @file
/// The legacy record in the EEPROM.

#include "radio_shell/eeprom_xtal_record.hpp"

#include <array>
#include <cstdint>

#include "radio/crystal_constants.hpp"
#include "radio/xtal_record.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 94D4-E8B4-64D6-8F5F
EepromXtalRecord::EepromXtalRecord(storage::Eeprom24& eeprom) noexcept
    : eeprom_(eeprom)
{
}

// uses-cert: stamp GOLD 06B9-54AF-7EBE-67AB
radio::RecordRead EepromXtalRecord::read() const noexcept
{
    std::array<std::uint8_t, radio::kLegacyXtalBytes> bytes{};
    if (!eeprom_.read(radio::kLegacyXtalAddress, bytes)) {
        return radio::RecordRead::failed(radio::RecordState::Unreadable);
    }
    return radio::decodeLegacyXtal(bytes);
}

}  // namespace radio_shell
