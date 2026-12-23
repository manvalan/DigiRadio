// uses-cert: stamp-file GOLD CEC5-3BE6-FB70-FA9B
/// @file
/// Millisecond clock that the test moves.
#pragma once

#include <cstdint>

#include "storage/fs_timing_recorder.hpp"
#include "storage/yield.hpp"

namespace storage_test {

/// Answers the time the test set.
// uses-cert: stamp GOLD FE37-AE82-9312-EEC3
class SteppedClock final : public storage::IClock {
public:
    // uses-cert: stamp GOLD 6533-96B4-08D7-63F9
    [[nodiscard]] std::uint32_t nowMs() const override { return at; }

    std::uint32_t at{0};
};

/// A recorder over its own stepped clock.
// uses-cert: stamp GOLD 50DC-A879-FC18-F6C6
struct Timing {
    /// The time the test sets.
    SteppedClock clock;
    /// The measures taken on it.
    storage::FsTimingRecorder recorder{clock};
};

}  // namespace storage_test
