// uses-cert: stamp-file GOLD 5287-070C-A1A8-CED8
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
// uses-cert: stamp GOLD A848-F9BB-EF04-185E
struct RdsStation {
    /// Programme identification.
    std::optional<RdsProgramId> programId{};
    /// Programme type.
    std::optional<ProgrammeType> programmeType{};
};

/// The clock times of the station.
// uses-cert: stamp GOLD 280C-B821-6D78-9BB0
struct RdsClock {
    /// The last one heard: for the views.
    std::optional<FmTimeReading> latest{};
    /// The last one two reads agree on: for the clock of the device.
    std::optional<FmTimeReading> trusted{};
};

/// One picture of the station; absent values were not received.
// uses-cert: stamp GOLD 0078-F291-8EAD-03C4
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
