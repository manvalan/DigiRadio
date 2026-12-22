// uses-cert: stamp-file GOLD 851D-88E8-4108-C3E1
/// @file
/// Port to the radio calibrations, given by the owner of the radio.
#pragma once

#include <expected>

#include "api/calibration_views.hpp"
#include "api/port_failure.hpp"

namespace api {

/// Stores the calibrations of the board. It writes the NVS only, never an
/// EEPROM, and never powers the analog section.
// uses-cert: stamp GOLD F7ED-D04D-7E38-B270
class IRadioCalibration {
public:
    /// Lets the concrete port release its resources.
    virtual ~IRadioCalibration() = default;

    /// Keeps the setting in the NVS as the default of its band and uses it
    /// from the next tune, within kPortReplyTimeoutMs. StoreFailed when it
    /// could not be saved.
    [[nodiscard]] virtual std::expected<void, PortFailure> saveAntennaCap(
        const AntennaCalibration& calibration) = 0;
};

}  // namespace api
