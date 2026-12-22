// uses-cert: stamp-file GOLD 7CD0-0CFA-D8E9-7FA9
/// @file
/// Two-state and few-state choices of the sound and path commands.
#pragma once

#include <cstdint>

namespace dsp {

/// Loudness correction of the Bluetooth output.
enum class LoudnessMode : std::uint8_t { Off, On };

/// A signal let through or silenced.
enum class MuteState : std::uint8_t { Passing, Muted };

/// The bass enhancer in or out of the signal.
enum class BassEnhancerMode : std::uint8_t { Off, On };

/// Both channels as recorded, or their sum on both.
enum class MonoMode : std::uint8_t { Off, On };

/// Programme lowered under the beep, or not.
enum class DuckState : std::uint8_t { Off, On };

/// What the outputs play; the values are the index of the selector.
enum class TestSignal : std::uint8_t { Programme, Tone, Pink };

/// Inputs with a level trim.
enum class TrimInput : std::uint8_t { Radio, Bluetooth, Esp32 };

/// Curve of the multiband compressor: the v1 one, or none.
enum class CompressorProfile : std::uint8_t { Factory, Bypass };

}  // namespace dsp
