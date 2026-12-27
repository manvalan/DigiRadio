// uses-cert: stamp-file GOLD C415-BA73-D77A-7D04
/// @file
/// The declared worst case of every section main composes in the health
/// card (main/health_wiring.cpp), and of the parts of its groups.
#pragma once

#include <array>
#include <string_view>
#include <vector>

#include "worst_case_tools.hpp"

namespace health_worst {

/// The members main lists in the card, in the order of healthSections().
constexpr auto kMainSectionNames = std::to_array<std::string_view>(
    {"bt", "confirm", "recovery", "ble_record", "radio", "fs", "setup_ap",
     "services", "power", "safe_copy", "button", "access", "radio_extra"});

/// "bt": real section, longest state, version, PROFILE and numbers.
[[nodiscard]] WorstCase worstBt();
/// "confirm": declared from its fields and the longest names.
[[nodiscard]] WorstCase worstConfirm();
/// "recovery": declared, with the installation of the recovery image.
[[nodiscard]] WorstCase worstRecovery();
/// "safe_copy": real section, longest outcome of the copy.
[[nodiscard]] WorstCase worstSafeCopy();
/// "ble_record": real section, a record of a newer firmware.
[[nodiscard]] WorstCase worstRecord();
/// "access": declared, every record missing.
[[nodiscard]] WorstCase worstAccess();
/// "setup_ap": declared, longest state and fault.
[[nodiscard]] WorstCase worstSetupAp();
/// "button": declared, longest outcome and the most overflows.
[[nodiscard]] WorstCase worstButton();
/// "fs": the renderer of the card over the longest snapshot.
[[nodiscard]] WorstCase worstFs();
/// "power": real section over the longest report, bound preference and
/// listening.
[[nodiscard]] WorstCase worstPower();
/// "radio": the renderer of the card over the longest radio health.
[[nodiscard]] WorstCase worstRadio();
/// "radio_extra": the group of main over the longest radio health and
/// slideshow.
[[nodiscard]] WorstCase worstRadioExtra();
/// The parts of "services" that main composes, each at its longest.
[[nodiscard]] std::vector<WorstCase> worstServicesParts();
/// "services": the group of those parts, as main builds it.
[[nodiscard]] WorstCase worstServices();

/// The worst case of every section of main, in the order of the card.
[[nodiscard]] std::vector<WorstCase> worstSectionsOfMain();

}  // namespace health_worst
