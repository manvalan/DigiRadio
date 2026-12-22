// uses-cert: stamp-file GOLD 19D3-6203-A063-4260
/// @file
/// What the radio task read and other tasks may show.
#pragma once

#include <optional>

#include "radio/dab_service_list.hpp"
#include "radio/rds_snapshot.hpp"

namespace radio {

/// The lists and texts of the station. About 3 KB.
// uses-cert: stamp GOLD 943F-5C20-7405-ECA0
struct RadioPublications {
    /// The DAB services read since the last tune.
    std::optional<ServiceList> services{};
    /// The RDS of the FM station; empty outside FM.
    RdsSnapshot programme{};
};

}  // namespace radio
