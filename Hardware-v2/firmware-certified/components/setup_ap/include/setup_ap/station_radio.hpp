// uses-cert: stamp-file GOLD 6B6C-D250-CF4C-29EC
/// @file
/// Port of the station whose driver the access point shares.
#pragma once

#include <expected>

#include "setup_ap/ap_state.hpp"

namespace setup_ap {

/// Stands for boot::IStationRadio (request B-1) until boot declares it.
// uses-cert: stamp GOLD CA6B-1D9D-A435-45BE
class IStationRadio {
public:
    /// Lets the concrete station release its resources.
    virtual ~IStationRadio() = default;

    /// Starts the station driver unless it already runs, so that a later
    /// join does not set the radio back to station only.
    [[nodiscard]] virtual std::expected<void, ApError> ensureStarted() = 0;
};

}  // namespace setup_ap
