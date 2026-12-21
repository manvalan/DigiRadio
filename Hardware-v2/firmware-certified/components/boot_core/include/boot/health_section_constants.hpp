// uses-cert: stamp-file GOLD 9453-9983-F2C6-A351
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

/// Names no section can take: the members the card already has, then the
/// names held for sections still to come. The change that brings one of
/// those sections takes its name out.
constexpr auto kReservedHealthNames = std::to_array<std::string_view>({
    kJsonFirmwareField,
    kJsonSlotField,
    kJsonSlotContentField,
    kJsonUptimeField,
    kJsonWifiField,
    kJsonWifiStateField,
    kJsonHttpField,
    kJsonConfirmedField,
    kJsonHistoryWriteField,
    kJsonHistoryErrorField,
    kJsonSafeSlotField,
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
    kJsonRadioField,
    kJsonBtField,
});

}  // namespace boot
