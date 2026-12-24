// uses-cert: stamp-file GOLD A1D6-051E-8781-40C2
/// @file
/// The crystal check.

#include "radio_api/xtal_diag.hpp"

#include <string>
#include <utility>

#include "radio_api/xtal_diag_constants.hpp"

namespace radio_api {

namespace {

/// Whether a record is there and cannot be used.
// uses-cert: stamp GOLD DCE5-E629-7C95-0E7A
bool isBroken(radio::RecordState state) noexcept
{
    return state == radio::RecordState::Corrupt ||
           state == radio::RecordState::Unreadable;
}

/// The frequency, the origin and the two states in words.
// uses-cert: stamp GOLD 963B-C695-0E2C-66E4
std::string detailOf(const radio::ResolvedCrystal& crystal)
{
    std::string text =
        std::to_string(crystal.params.crystal.value().value());
    text += ' ';
    text += kXtalOriginNames[std::to_underlying(crystal.origin)];
    text += kXtalNvsLabel;
    text += kXtalStateNames[std::to_underlying(crystal.nvs)];
    text += kXtalEepromLabel;
    text += kXtalStateNames[std::to_underlying(crystal.eeprom)];
    return text;
}

}  // namespace

// uses-cert: stamp GOLD A8A0-896C-D156-6785
api::DiagCheck xtalDiagCheck(const radio::ResolvedCrystal& crystal)
{
    const bool broken = isBroken(crystal.nvs) || isBroken(crystal.eeprom);
    return {kXtalCheckName,
            broken ? api::CheckOutcome::MeasuredFailed
                   : api::CheckOutcome::MeasuredOk,
            detailOf(crystal)};
}

}  // namespace radio_api
