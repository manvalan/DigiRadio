// uses-cert: stamp-file GOLD 7FA9-E0BD-6BEF-2419
/// @file
/// A radio health source that answers with what the test put in it.
#pragma once

#include "radio/radio_health_source.hpp"

namespace radio_test {

/// Source whose health is a public value.
// uses-cert: stamp GOLD D46E-31A3-5B24-B3A6
class FakeRadioHealthSource final : public radio::IRadioHealthSource {
public:
    /// The value handed out.
    // uses-cert: stamp GOLD DF61-187C-C909-7921
    [[nodiscard]] radio::RadioHealth health() const override
    {
        return value;
    }

    radio::RadioHealth value{};
};

}  // namespace radio_test
