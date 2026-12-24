// uses-cert: stamp-file GOLD A55A-802F-57BB-6E2B
/// @file
/// A radio health source that answers with what the test put in it.
#pragma once

#include "radio/radio_health_source.hpp"

namespace radio_test {

/// Source whose health is a public value.
// uses-cert: stamp GOLD 7BD8-1F8D-DDF5-91A3
class FakeRadioHealthSource final : public radio::IRadioHealthSource {
public:
    /// The value handed out.
    // uses-cert: stamp GOLD 1BF6-85CF-CE0E-F1FC
    [[nodiscard]] radio::RadioHealth health() const override
    {
        return value;
    }

    radio::RadioHealth value{};
};

}  // namespace radio_test
