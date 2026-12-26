// uses-cert: stamp-file GOLD D080-2B83-6D00-23E1
/// @file
/// The policy of the writes of the optical power; the register is in
/// datasheet_register_constants.hpp. Values only: no function lives here.
#pragma once

#include <cstdint>

namespace dsp {

/// Writes of a command: the first and one retry.
constexpr std::uint32_t kSpdifTxAttempts = 2;

}  // namespace dsp
