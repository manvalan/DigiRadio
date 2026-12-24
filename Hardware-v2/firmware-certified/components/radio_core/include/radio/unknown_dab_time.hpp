// uses-cert: stamp-file GOLD 50E4-52D4-FF3B-CE9F
/// @file
/// The DAB time while nothing reads it.
#pragma once

#include <optional>

#include "radio/dab_time_source.hpp"

namespace radio {

/// Never knows the time: a picture is shown as soon as it is whole.
// uses-cert: stamp GOLD 89A8-B969-4354-54D1
class UnknownDabTime final : public IDabTimeSource {
public:
    /// Nothing.
    // uses-cert: stamp GOLD C3CD-4D0A-3F78-1316
    [[nodiscard]] std::optional<DabTimeReading> latestTime() const override
    {
        return std::nullopt;
    }
};

}  // namespace radio
