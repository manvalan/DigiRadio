// uses-cert: stamp-file GOLD C067-2F3E-7B1A-54AE
/// @file
/// Port of a job that the radio service lends its chip to.
#pragma once

#include "radio/radio_error.hpp"
#include "radio/radio_hardware.hpp"

namespace radio {

/// One periodic job on the chip. The service calls it only while the chip
/// may be used.
// uses-cert: stamp GOLD BAD8-255D-E57F-C006
class IChipWork {
public:
    virtual ~IChipWork() = default;

    /// Does the job; only the radio task calls it.
    [[nodiscard]] virtual RadioStatus run(RadioHardware& radio) = 0;
};

}  // namespace radio
