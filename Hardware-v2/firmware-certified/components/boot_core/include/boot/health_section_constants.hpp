// uses-cert: stamp-file GOLD 05E5-663A-EE98-5C0E
/// @file
/// Limits of the health sections and the names they cannot take.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

#include "boot/json_constants.hpp"

namespace boot {

/// Most sections the health card accepts.
constexpr std::size_t kMaxHealthSections = 12;

/// Longest value of a section, in bytes.
constexpr std::size_t kMaxHealthSectionBytes = 512;

/// Names of the members the card already has.
constexpr auto kReservedHealthNames = std::to_array<std::string_view>({
    kJsonFirmwareField,
    kJsonSlotField,
    kJsonSlotContentField,
    kJsonUptimeField,
    kJsonWifiField,
    kJsonHttpField,
    kJsonConfirmedField,
    kJsonHistoryWriteField,
    kJsonHistoryErrorField,
    kJsonSafeSlotField,
    kJsonSafeReturnFailedField,
    kJsonResetReasonField,
    kJsonAbnormalCountField,
    kJsonRssiField,
    kJsonBssidField,
    kJsonChannelField,
    kJsonRoamMovesField,
    kJsonRoamErrorField,
    kJsonBleField,
    kJsonStatusField,
    kJsonFwField,
    kJsonSerialField,
    kJsonEui64Field,
    kJsonChipsField,
});

}  // namespace boot
