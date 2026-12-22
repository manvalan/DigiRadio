// uses-cert: stamp-file GOLD 5741-8C5D-56ED-795C
/// @file
/// What is published of the programme on air.
#pragma once

#include <cstdint>

#include "radio/dynamic_label_state.hpp"

namespace radio {

/// Data blocks since the boot of the board.
// uses-cert: stamp GOLD 12C3-EA83-2B80-442C
struct DataCounters {
    /// Blocks of the service on air.
    std::uint32_t read{0};
    /// Blocks refused: of another service, broken, segmented or unreadable.
    std::uint32_t discarded{0};
    /// Times the chip said its queue had overflowed.
    std::uint32_t lost{0};

    /// Same counts.
    [[nodiscard]] bool operator==(const DataCounters&) const = default;
};

/// The published copy.
// uses-cert: stamp GOLD 1EB6-6AC2-C614-0AA7
struct ProgrammeMetadata {
    DynamicLabelView label{};
    DataCounters counters{};
};

/// Port that any task reads the programme from.
// uses-cert: stamp GOLD 63C2-75F2-543C-7082
class IProgrammeMetadataSource {
public:
    virtual ~IProgrammeMetadataSource() = default;

    /// The last published copy. About 1 KB; uses no bus.
    [[nodiscard]] virtual ProgrammeMetadata metadata() const = 0;
};

}  // namespace radio
