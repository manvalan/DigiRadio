// uses-cert: stamp-file GOLD 1936-EE37-349B-AE8E
/// @file
/// The run of the probes, once at boot. Target only.
#pragma once

#include "probe_record.hpp"
#include "storage/u3_bit_bang.hpp"

namespace u3probe {

/// Runs (a) to (f), each after the recovery of U3, keeps the answers and
/// publishes them. Leaves the pads released and no SPI bus taken.
void runProbes(storage::IU3ReadPins& pins, ProbeRecord& record);

}  // namespace u3probe
