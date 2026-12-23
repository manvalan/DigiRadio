// uses-cert: stamp-file GOLD 41F8-656C-94EF-21F7
/// @file
/// The ADC of the BQ25896: one conversion at a time, and VBUS_GD.
#pragma once

#include <optional>

#include "platform/platform_error.hpp"
#include "power/bq25896_io.hpp"
#include "power/charger_measurements.hpp"

namespace power {

/// The ADC of one charger, over its register access; the write of REG02
/// goes through the same identity check as every other write.
// uses-cert: stamp GOLD CA0C-5898-BBC8-469B
class Bq25896Adc {
public:
    /// Uses the access of the charger, which must outlive this.
    // uses-cert: stamp GOLD E94B-6765-67AA-1332
    explicit Bq25896Adc(Bq25896Io& io) noexcept : io_{io} {}

    /// Starts one ADC conversion: CONV_START 1, CONV_RATE 0 and FORCE_DPDM
    /// 0 in REG02, the other bits kept, all read back (p.35). It does not
    /// wait. With the battery only, the ADC works above SYS_MIN (p.25).
    [[nodiscard]] platform::PlatformStatus startConversion();

    /// The results of the conversion asked before; nothing while
    /// CONV_START still reads 1. The caller asks only after a start that
    /// succeeded: otherwise the registers hold no measurement of its own.
    [[nodiscard]] platform::PlatformResult<
        std::optional<ChargerMeasurements>> measurements();

    /// VBUS_GD of REG11, read now (p.48).
    [[nodiscard]] platform::PlatformResult<VbusPresence> vbus();

private:
    /// Reads REG0E, REG0F, REG11 and REG12, in this order.
    [[nodiscard]] platform::PlatformResult<AdcBytes> readAdc();

    Bq25896Io& io_;
};

}  // namespace power
