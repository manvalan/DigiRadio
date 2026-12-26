// uses-cert: stamp-file GOLD 06BE-57F8-3BD1-4FA7
/// @file
/// The DSP program image built into the firmware. ESP-IDF builds only.
#pragma once

#include <cstdint>
#include <span>

namespace dsp_shell {

/// The bytes of dsp_program_v6.bin, held in flash for the whole run. They
/// are not checked here: dsp::ProgramImage::parse does it.
[[nodiscard]] std::span<const std::uint8_t> embeddedProgram() noexcept;

}  // namespace dsp_shell
