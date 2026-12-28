// uses-cert: stamp-file GOLD 8C62-D1DC-173A-E567
/// @file
/// What the radio task read and other tasks may show.
#pragma once

#include <cstddef>
#include <optional>

#include "radio/dab_service_list.hpp"
#include "radio/rds_snapshot.hpp"
#include "radio/rds_stats.hpp"

namespace radio {

/// The lists and texts of the station. The DAB services are lent, not
/// copied: a ServiceList (about 3 KB) never crosses the stack of the radio
/// task. Use it before the next command changes them.
// uses-cert: stamp GOLD E3A3-E405-566A-10AB
struct RadioPublications {
    /// The DAB services read since the last tune, as the tuner keeps them.
    const std::optional<ServiceList>& services;
    /// The RDS of the FM station; empty outside FM.
    RdsSnapshot programme{};
    /// Its reception counters since the chip booted FM.
    RdsStats reception{};
    /// The tunes the radio made by itself so far (SelfTunes).
    std::size_t selfTunes = 0;
};

}  // namespace radio
