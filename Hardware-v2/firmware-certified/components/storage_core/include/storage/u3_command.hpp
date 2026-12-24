// uses-cert: stamp-file GOLD 1DE1-EF43-1CF0-6EFA
/// @file
/// The only commands the filesystem sends to U3. There is no way to name
/// a chip erase, a status write or a reset.
#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <utility>

#include "storage/spi_nor_constants.hpp"
#include "storage/u3_command_constants.hpp"

namespace storage {

/// A command of the filesystem to U3.
enum class U3Command : std::uint8_t {
    /// 9F, the three ID bytes.
    ReadId,
    /// 05, status register 1.
    ReadStatus,
    /// 03, data from an address on.
    Read,
    /// 06, before every program and erase.
    WriteEnable,
    /// 02, one page.
    PageProgram,
    /// 20, one 4 KiB sector.
    SectorErase,
};

/// Every command, for the checks below.
inline constexpr std::array kU3Commands{
    U3Command::ReadId,      U3Command::ReadStatus,  U3Command::Read,
    U3Command::WriteEnable, U3Command::PageProgram, U3Command::SectorErase};

/// The opcode of every command, in the order of U3Command.
inline constexpr std::array kU3Opcodes{kOpReadJedecId, kOpReadStatus,
                                       kOpReadData,    kOpWriteEnable,
                                       kOpPageProgram, kOpSectorErase};

static_assert(kU3Opcodes.size() == kU3Commands.size());

/// The opcode sent for the command.
// uses-cert: stamp GOLD C9FE-7BCA-5007-437A
[[nodiscard]] constexpr std::uint8_t opcodeOf(U3Command command) noexcept
{
    return kU3Opcodes[std::to_underlying(command)];
}

/// True when no command of the filesystem maps to a forbidden opcode.
// uses-cert: stamp GOLD 8CCC-4A1C-6447-79AF
[[nodiscard]] constexpr bool commandsAreSafe() noexcept
{
    return std::ranges::none_of(kU3Commands, [](U3Command command) {
        return std::ranges::contains(kForbiddenU3Opcodes, opcodeOf(command));
    });
}

static_assert(commandsAreSafe());

}  // namespace storage
