// uses-cert: stamp-file GOLD F1DD-E38A-80F7-A3A2
/// @file
/// One read of U3 through an SPI controller. Target only. The only bytes it
/// can send are AB and the two opcodes of storage::U3ReadCommand.
#pragma once

#include "probe_record.hpp"
#include "spi_variants.hpp"

namespace u3probe {

/// Takes the bus on the pads of U3, wakes the part, reads ID and status and
/// gives the bus back. The pads must be free.
[[nodiscard]] ProbeResult probeSpi(const SpiVariant& variant);

}  // namespace u3probe
