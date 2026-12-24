// uses-cert: stamp-file GOLD E58C-39C1-8961-D513
/// @file
/// What is published of the programme on air.
#pragma once

#include <cstdint>
#include <optional>

#include "radio/dab_command.hpp"
#include "radio/dynamic_label_state.hpp"

namespace radio {

/// Data blocks since the boot of the board.
// uses-cert: stamp GOLD B1BC-8B38-7A9C-4C80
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
// uses-cert: stamp GOLD 070A-E899-EC01-5937
struct ProgrammeMetadata {
    DynamicLabelView label{};
    DataCounters counters{};
    /// The service on air; empty when none plays.
    std::optional<DabServiceRef> onAir{};
};

/// Port that any task reads the programme from.
// uses-cert: stamp GOLD 5A46-C26A-5CB1-7844
class IProgrammeMetadataSource {
public:
    virtual ~IProgrammeMetadataSource() = default;

    /// The last published copy. About 1 KB; uses no bus.
    [[nodiscard]] virtual ProgrammeMetadata metadata() const = 0;
};

}  // namespace radio
