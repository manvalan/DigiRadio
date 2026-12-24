// uses-cert: stamp-file GOLD 2C87-9D18-5880-3A88
/// @file
/// The servers of the time of the product and what the client is given.
#pragma once

#include <array>
#include <cstddef>
#include <expected>

#include "svc_shell/sntp_api.hpp"

namespace svc_shell {

/// The configuration of the client of the board, in plain values.
// uses-cert: stamp GOLD E01D-7526-7BDA-063B
struct SntpPlan {
    /// Ask the home network for its server.
    bool serverFromDhcp;
    /// Put the fixed servers back after every new address.
    bool renewAfterNewAddress;
    /// Place of the first fixed server in the list of the client.
    std::size_t firstFixedIndex;
    /// The fixed names; they live as long as the settings they come from.
    std::array<const char*, kNtpFixedServers> fixed;
};

/// The settings of the product.
[[nodiscard]] std::expected<SntpSettings, NtpServerNameError>
defaultSntpSettings();

/// What the client is given for the settings, which must outlive the plan.
[[nodiscard]] SntpPlan sntpPlanOf(const SntpSettings& settings);

}  // namespace svc_shell
