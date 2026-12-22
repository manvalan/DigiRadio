// uses-cert: stamp-file GOLD 918A-C313-DB77-BE4C
/// @file
/// Service following behind its port of the HTTP layer.
#pragma once

#include <expected>

#include "api/af_follow.hpp"
#include "radio/af_control_box.hpp"
#include "radio/analog_state.hpp"

namespace radio_api {

/// Implements api::IAfFollow over the box the radio task reads. It never
/// reaches the radio.
// uses-cert: stamp GOLD 827E-A14C-5CBE-51B0
class AfFollowAdapter final : public api::IAfFollow {
public:
    /// The box must outlive the adapter.
    // uses-cert: stamp GOLD 3C75-8A15-2231-24F8
    AfFollowAdapter(radio::AfControlBox& box,
                    const radio::IAnalogState& analog) noexcept
        : box_(box), analog_(analog)
    {
    }

    /// See the interface.
    [[nodiscard]] std::expected<api::AfStatsView, api::PortFailure> stats()
        const override;

    /// See the interface.
    [[nodiscard]] std::expected<void, api::PortFailure> apply(
        const api::AfSettings& settings) override;

private:
    radio::AfControlBox& box_;
    const radio::IAnalogState& analog_;
};

}  // namespace radio_api
