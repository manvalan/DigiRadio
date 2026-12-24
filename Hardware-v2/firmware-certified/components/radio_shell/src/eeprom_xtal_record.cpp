// uses-cert: stamp-file GOLD 7AB1-9D14-084B-139E
/// @file
/// The legacy record in the EEPROM.

#include "radio_shell/eeprom_xtal_record.hpp"

#include <array>
#include <cstdint>

#include "radio/crystal_constants.hpp"
#include "radio/xtal_record.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD DC19-7A79-5F26-B662
EepromXtalRecord::EepromXtalRecord(storage::Eeprom24& eeprom) noexcept
    : eeprom_(eeprom)
{
}

// uses-cert: stamp GOLD 98C8-0089-315D-BEAC
radio::RecordRead EepromXtalRecord::read() const noexcept
{
    std::array<std::uint8_t, radio::kLegacyXtalBytes> bytes{};
    if (!eeprom_.read(radio::kLegacyXtalAddress, bytes)) {
        return radio::RecordRead::failed(radio::RecordState::Unreadable);
    }
    return radio::decodeLegacyXtal(bytes);
}

}  // namespace radio_shell
