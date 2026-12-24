// uses-cert: stamp-file GOLD C3AC-19C9-1776-E8F8
/// @file
/// A radio use the test sets.
#pragma once

#include "radio/radio_use.hpp"

namespace radio_test {

/// Listening until the test says otherwise.
// uses-cert: stamp GOLD 4953-4A3E-7533-806D
class FakeRadioUse final : public radio::IRadioUse {
public:
    // uses-cert: stamp GOLD 6B9F-8C48-00A9-5332
    [[nodiscard]] radio::RadioUse use() const override { return now; }

    radio::RadioUse now = radio::RadioUse::Listening;
};

}  // namespace radio_test
