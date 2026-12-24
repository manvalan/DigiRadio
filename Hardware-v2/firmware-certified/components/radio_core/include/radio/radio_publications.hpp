// uses-cert: stamp-file GOLD DBF9-C76D-7ED1-9265
/// @file
/// What the radio task read and other tasks may show.
#pragma once

#include <optional>

#include "radio/dab_service_list.hpp"
#include "radio/rds_snapshot.hpp"
#include "radio/rds_stats.hpp"

namespace radio {

/// The lists and texts of the station. About 3 KB.
// uses-cert: stamp GOLD 7CAF-A765-A2BF-7439
struct RadioPublications {
    /// The DAB services read since the last tune.
    std::optional<ServiceList> services{};
    /// The RDS of the FM station; empty outside FM.
    RdsSnapshot programme{};
    /// Its reception counters since the chip booted FM.
    RdsStats reception{};
};

}  // namespace radio
