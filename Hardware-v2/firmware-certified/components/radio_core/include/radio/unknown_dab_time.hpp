// uses-cert: stamp-file GOLD 631A-9FC0-59B2-7A60
/// @file
/// The DAB time while nothing reads it.
#pragma once

#include <optional>

#include "radio/dab_time_source.hpp"

namespace radio {

/// Never knows the time: a picture is shown as soon as it is whole.
// uses-cert: stamp GOLD 1202-5B0E-7217-CFFE
class UnknownDabTime final : public IDabTimeSource {
public:
    /// Nothing.
    // uses-cert: stamp GOLD 3FDF-E67F-C873-EBC1
    [[nodiscard]] std::optional<DabTimeReading> latestTime() const override
    {
        return std::nullopt;
    }
};

}  // namespace radio
