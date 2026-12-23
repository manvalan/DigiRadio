// uses-cert: stamp-file GOLD 740A-5AFB-A90D-15AE
/// @file
/// Words of the readings of the radio and of the image store. Values only.
#pragma once

namespace diag {

/// The radio does not exist yet, or its start never ran.
inline constexpr char kRadioNotBuiltDetail[] = "radio_not_built";

/// The analog side is off: the chip cannot be judged.
inline constexpr char kAnalogOffDetail[] = "analog_off";

/// No application runs on the chip.
inline constexpr char kChipNotBootedDetail[] = "not_booted";

/// The FM application runs.
inline constexpr char kFmBootedDetail[] = "fm_booted";

/// The DAB application runs.
inline constexpr char kDabBootedDetail[] = "dab_booted";

/// The image store was not inspected.
inline constexpr char kStoreNotInspectedDetail[] = "not_inspected";

}  // namespace diag
