// uses-cert: stamp-file GOLD E2DE-CF08-F62A-8AB7
/// @file
/// PI and PTY.

#include "radio/rds_values.hpp"

#include "radio/rds_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD EFE9-0155-5048-14C3
RadioResult<RdsProgramId> RdsProgramId::make(std::uint16_t code) noexcept
{
    if (code == 0) {
        return std::unexpected(RadioError::BadArgument);
    }
    return RdsProgramId(code);
}

// uses-cert: stamp GOLD 668D-5326-442D-51A8
RdsProgramId::RdsProgramId(std::uint16_t code) noexcept : code_(code) {}

// uses-cert: stamp GOLD ADD7-829D-EFA4-39FE
std::uint16_t RdsProgramId::value() const noexcept
{
    return code_;
}

// uses-cert: stamp GOLD 9A59-0FA8-0FBB-438C
RadioResult<ProgrammeType> ProgrammeType::make(std::uint8_t code) noexcept
{
    if (code >= kProgrammeTypes) {
        return std::unexpected(RadioError::BadArgument);
    }
    return ProgrammeType(code);
}

// uses-cert: stamp GOLD EE00-26A5-4C2F-516C
ProgrammeType::ProgrammeType(std::uint8_t code) noexcept : code_(code) {}

// uses-cert: stamp GOLD 7802-CA70-D327-2DCE
std::uint8_t ProgrammeType::value() const noexcept
{
    return code_;
}

}  // namespace radio
