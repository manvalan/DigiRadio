// uses-cert: stamp-file GOLD 0491-9E31-5073-2BD7
/// @file
/// The crystal check.

#include "radio_api/xtal_diag.hpp"

#include <string>
#include <utility>

#include "radio_api/xtal_diag_constants.hpp"

namespace radio_api {

namespace {

/// Whether a record is there and cannot be used.
// uses-cert: stamp GOLD 951E-D410-7717-8600
bool isBroken(radio::RecordState state) noexcept
{
    return state == radio::RecordState::Corrupt ||
           state == radio::RecordState::Unreadable;
}

/// The frequency, the origin and the two states in words.
// uses-cert: stamp GOLD 1B78-7F3E-BB33-F570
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

// uses-cert: stamp GOLD F59F-4A55-971E-CE40
api::DiagCheck xtalDiagCheck(const radio::ResolvedCrystal& crystal)
{
    const bool broken = isBroken(crystal.nvs) || isBroken(crystal.eeprom);
    return {kXtalCheckName,
            broken ? api::CheckOutcome::MeasuredFailed
                   : api::CheckOutcome::MeasuredOk,
            detailOf(crystal)};
}

}  // namespace radio_api
