// uses-cert: stamp-file GOLD CEBA-C4A2-8AE5-8A16
/// @file
/// Words of the readings of the radio and of the image store. Values only.
#pragma once

namespace diag {

/// The radio does not exist yet, or its start never ran.
inline constexpr char kRadioNotBuiltDetail[] = "radio_not_built";

/// The analog side is off: the chip cannot be judged.
inline constexpr char kAnalogOffDetail[] = "analog_off";

/// No band was ever asked of the chip: nothing has tried to boot it.
inline constexpr char kNotRequestedDetail[] = "not_requested";

/// No application runs on the chip.
inline constexpr char kChipNotBootedDetail[] = "not_booted";

/// The FM application runs.
inline constexpr char kFmBootedDetail[] = "fm_booted";

/// The DAB application runs.
inline constexpr char kDabBootedDetail[] = "dab_booted";

/// The image store was not inspected.
inline constexpr char kStoreNotInspectedDetail[] = "not_inspected";

}  // namespace diag
