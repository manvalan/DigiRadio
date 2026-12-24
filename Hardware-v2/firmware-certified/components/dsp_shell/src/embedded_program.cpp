// uses-cert: stamp-file GOLD 0754-5B71-E5A1-A88E
/// @file
/// The DSP program image, from the symbols that EMBED_FILES of dsp_core
/// gives to the linker.
#include "dsp_shell/embedded_program.hpp"

extern const std::uint8_t programStart[] asm(
    "_binary_dsp_program_v5_bin_start");
extern const std::uint8_t programEnd[] asm("_binary_dsp_program_v5_bin_end");

namespace dsp_shell {

// uses-cert: stamp GOLD 597D-C9CB-F66C-945C
std::span<const std::uint8_t> embeddedProgram() noexcept
{
    return {programStart, programEnd};
}

}  // namespace dsp_shell
