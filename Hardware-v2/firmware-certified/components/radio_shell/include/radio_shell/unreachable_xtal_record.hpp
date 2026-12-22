// uses-cert: stamp-file GOLD B040-7D7D-90E1-2BB4
/// @file
/// The legacy record of an EEPROM that cannot be reached.
#pragma once

#include "radio/xtal_stores.hpp"

namespace radio_shell {

/// What a board whose EEPROM bus cannot be opened gives the radio: the
/// record is Unreadable.
// uses-cert: stamp GOLD 41F7-4B9E-4100-951B
class UnreachableXtalRecord final : public radio::ILegacyXtalRecord {
public:
    /// Always Unreadable.
    // uses-cert: stamp GOLD 7343-4CFF-3B5C-1B7F
    [[nodiscard]] radio::RecordRead read() const noexcept override
    {
        return radio::RecordRead::failed(radio::RecordState::Unreadable);
    }
};

}  // namespace radio_shell
