// uses-cert: stamp-file GOLD 0579-A1CB-6016-C590
/// @file
/// PI and PTY.

#include "radio/rds_values.hpp"

#include "radio/rds_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 7F74-4737-65C0-E713
RadioResult<RdsProgramId> RdsProgramId::make(std::uint16_t code) noexcept
{
    if (code == 0) {
        return std::unexpected(RadioError::BadArgument);
    }
    return RdsProgramId(code);
}

// uses-cert: stamp GOLD 6508-A9ED-1824-F5D8
RdsProgramId::RdsProgramId(std::uint16_t code) noexcept : code_(code) {}

// uses-cert: stamp GOLD FC7A-B1D8-97B3-5D96
std::uint16_t RdsProgramId::value() const noexcept
{
    return code_;
}

// uses-cert: stamp GOLD 6376-82C5-A77C-250A
RadioResult<ProgrammeType> ProgrammeType::make(std::uint8_t code) noexcept
{
    if (code >= kProgrammeTypes) {
        return std::unexpected(RadioError::BadArgument);
    }
    return ProgrammeType(code);
}

// uses-cert: stamp GOLD C4DB-ECD7-6244-FA80
ProgrammeType::ProgrammeType(std::uint8_t code) noexcept : code_(code) {}

// uses-cert: stamp GOLD 1554-E3B5-6447-C034
std::uint8_t ProgrammeType::value() const noexcept
{
    return code_;
}

}  // namespace radio
