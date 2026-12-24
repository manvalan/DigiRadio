// uses-cert: stamp-file GOLD E518-DA21-9A43-EF24
/// @file
/// The legacy record of an EEPROM that cannot be reached.
#pragma once

#include "radio/xtal_stores.hpp"

namespace radio_shell {

/// What a board whose EEPROM bus cannot be opened gives the radio: the
/// record is Unreadable.
// uses-cert: stamp GOLD 7078-DD75-1B1D-80D2
class UnreachableXtalRecord final : public radio::ILegacyXtalRecord {
public:
    /// Always Unreadable.
    // uses-cert: stamp GOLD 97A4-7639-1890-F277
    [[nodiscard]] radio::RecordRead read() const noexcept override
    {
        return radio::RecordRead::failed(radio::RecordState::Unreadable);
    }
};

}  // namespace radio_shell
