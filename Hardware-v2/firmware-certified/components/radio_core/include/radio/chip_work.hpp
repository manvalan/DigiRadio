// uses-cert: stamp-file GOLD 4665-074F-DCE3-622C
/// @file
/// Port of a job that the radio service lends its chip to.
#pragma once

#include "radio/radio_error.hpp"
#include "radio/radio_hardware.hpp"

namespace radio {

/// One periodic job on the chip. The service calls it only while the chip
/// may be used.
// uses-cert: stamp GOLD 38E7-3877-3B97-20AA
class IChipWork {
public:
    virtual ~IChipWork() = default;

    /// Does the job; only the radio task calls it.
    [[nodiscard]] virtual RadioStatus run(RadioHardware& radio) = 0;
};

}  // namespace radio
