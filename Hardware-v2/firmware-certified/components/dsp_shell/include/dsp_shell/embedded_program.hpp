// uses-cert: stamp-file GOLD B783-F48E-E380-F275
/// @file
/// The DSP program image built into the firmware. ESP-IDF builds only.
#pragma once

#include <cstdint>
#include <span>

namespace dsp_shell {

/// The bytes of dsp_program_v5.bin, held in flash for the whole run. They
/// are not checked here: dsp::ProgramImage::parse does it.
[[nodiscard]] std::span<const std::uint8_t> embeddedProgram() noexcept;

}  // namespace dsp_shell
