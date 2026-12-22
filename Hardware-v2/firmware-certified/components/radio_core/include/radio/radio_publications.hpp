// uses-cert: stamp-file GOLD 2040-5EB8-3069-014E
/// @file
/// What the radio task read and other tasks may show.
#pragma once

#include <optional>

#include "radio/dab_service_list.hpp"
#include "radio/rds_snapshot.hpp"
#include "radio/rds_stats.hpp"

namespace radio {

/// The lists and texts of the station. About 3 KB.
// uses-cert: stamp GOLD 4494-9A50-8C2A-5F6E
struct RadioPublications {
    /// The DAB services read since the last tune.
    std::optional<ServiceList> services{};
    /// The RDS of the FM station; empty outside FM.
    RdsSnapshot programme{};
    /// Its reception counters since the chip booted FM.
    RdsStats reception{};
};

}  // namespace radio
