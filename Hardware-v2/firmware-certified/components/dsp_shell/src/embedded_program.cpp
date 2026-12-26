// uses-cert: stamp-file GOLD 966A-95E6-3C1C-52A4
/// @file
/// The DSP program image, from the symbols that EMBED_FILES of dsp_core
/// gives to the linker.
#include "dsp_shell/embedded_program.hpp"

extern const std::uint8_t programStart[] asm(
    "_binary_dsp_program_v6_bin_start");
extern const std::uint8_t programEnd[] asm("_binary_dsp_program_v6_bin_end");

namespace dsp_shell {

// uses-cert: stamp GOLD 597D-C9CB-F66C-945C
std::span<const std::uint8_t> embeddedProgram() noexcept
{
    return {programStart, programEnd};
}

}  // namespace dsp_shell
