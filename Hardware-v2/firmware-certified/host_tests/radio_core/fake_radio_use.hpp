// uses-cert: stamp-file GOLD 8197-E451-B967-DACA
/// @file
/// A radio use the test sets.
#pragma once

#include "radio/radio_use.hpp"

namespace radio_test {

/// Listening until the test says otherwise.
// uses-cert: stamp GOLD D1A5-B771-BC0E-14E1
class FakeRadioUse final : public radio::IRadioUse {
public:
    // uses-cert: stamp GOLD B268-C2FB-0CEE-DAAB
    [[nodiscard]] radio::RadioUse use() const override { return now; }

    radio::RadioUse now = radio::RadioUse::Listening;
};

}  // namespace radio_test
