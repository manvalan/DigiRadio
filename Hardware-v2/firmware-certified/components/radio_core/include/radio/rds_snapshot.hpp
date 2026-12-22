// uses-cert: stamp-file GOLD 728D-408C-D113-F925
/// @file
/// Everything the radio publishes about the FM station.
#pragma once

#include <optional>

#include "radio/af_list.hpp"
#include "radio/broadcast_text.hpp"
#include "radio/fm_time.hpp"
#include "radio/rds_types.hpp"
#include "radio/rds_values.hpp"
#include "radio/rt_plus_item.hpp"

namespace radio {

/// PI and PTY.
// uses-cert: stamp GOLD C214-F67B-9A3A-4EF6
struct RdsStation {
    /// Programme identification.
    std::optional<RdsProgramId> programId{};
    /// Programme type.
    std::optional<ProgrammeType> programmeType{};
};

/// The clock times of the station.
// uses-cert: stamp GOLD 2DBF-C25B-34B9-3A8C
struct RdsClock {
    /// The last one heard: for the views.
    std::optional<FmTimeReading> latest{};
    /// The last one two reads agree on: for the clock of the device.
    std::optional<FmTimeReading> trusted{};
};

/// One picture of the station; absent values were not received.
// uses-cert: stamp GOLD 3235-9568-344E-C1AA
struct RdsSnapshot {
    /// Who it is.
    RdsStation station{};
    /// Its name (PS).
    std::optional<PsName> name{};
    /// Its RadioText.
    std::optional<RadioText> text{};
    /// Title and artist from RT+.
    RtPlusItem item{};
    /// Alternative frequencies.
    AfList alternates{};
    /// Its clock.
    RdsClock clock{};
    /// Whether the chip hears RDS now.
    RdsSync sync = RdsSync::Lost;
};

}  // namespace radio
