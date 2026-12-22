// uses-cert: stamp-file GOLD F143-E290-B5DB-90CD
/// @file
/// Alternative frequencies from group 0A.
#pragma once

#include <cstdint>

#include "radio/af_list.hpp"
#include "radio/rds_group.hpp"

namespace radio {

/// Collects the AF codes of clean 0A groups.
// uses-cert: stamp GOLD 4370-9D34-D676-DE92
class AfCollector {
public:
    /// Takes the two codes of a 0A group; other groups are ignored.
    void apply(const RdsGroup& group) noexcept;

    /// What was collected.
    [[nodiscard]] AfList list() const noexcept;

    /// Forgets the station.
    void reset() noexcept;

private:
    /// Adds the frequency of a code, when it is one of the FM band.
    void add(std::uint8_t code) noexcept;

    AfList list_;
};

}  // namespace radio
