// uses-cert: stamp-file GOLD D4C6-4D04-BDE3-A0F4
/// @file
/// Service following behind its port of the HTTP layer.
#pragma once

#include <expected>

#include "api/af_follow.hpp"
#include "radio/af_control_box.hpp"

namespace radio_api {

/// Implements api::IAfFollow over the box the radio task reads. It never
/// reaches the radio.
// uses-cert: stamp GOLD 29BA-D4F7-C551-8345
class AfFollowAdapter final : public api::IAfFollow {
public:
    /// The box must outlive the adapter.
    // uses-cert: stamp GOLD 0BDB-CF87-8D70-32BB
    explicit AfFollowAdapter(radio::AfControlBox& box) noexcept : box_(box) {}

    /// See the interface.
    [[nodiscard]] std::expected<api::AfFollowView, api::PortFailure> view()
        const override;

    /// See the interface.
    [[nodiscard]] std::expected<void, api::PortFailure> apply(
        const radio::AfChange& change) override;

private:
    radio::AfControlBox& box_;
};

}  // namespace radio_api
