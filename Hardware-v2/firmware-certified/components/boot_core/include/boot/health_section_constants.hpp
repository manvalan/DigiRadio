// uses-cert: stamp-file GOLD 99B7-47F5-1D8A-A6C5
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

/// Longest name of a section, in bytes.
constexpr std::size_t kMaxHealthSectionNameBytes = 32;

/// Longest firmware name of the build the body limit accounts for.
constexpr std::size_t kMaxHealthFirmwareBytes = 64;

/// Longest image version: the field of the ESP-IDF app descriptor.
constexpr std::size_t kMaxHealthImageVersionBytes = 32;

/// Share of the body for the card, with every value at its longest.
constexpr std::size_t kMaxHealthCardBytes = 640;

/// Share of the body for the members of the app, at their longest.
constexpr std::size_t kMaxHealthAppBytes = 320;

/// Longest text around the value of a section: the name with every byte
/// escaped, its two quotes, the colon and the comma.
constexpr std::size_t kMaxHealthMemberOverheadBytes =
    2 * kMaxHealthSectionNameBytes + 2 + 1 + 1;

/// Longest member of a section written as null (four bytes).
constexpr std::size_t kMaxHealthNullMemberBytes =
    kMaxHealthMemberOverheadBytes + sizeof(kJsonNull) - 1;

/// Longest body of the health card. A section that would pass it is written
/// as null.
constexpr std::size_t kMaxHealthBodyBytes =
    kMaxHealthCardBytes + kMaxHealthAppBytes +
    kMaxHealthSections *
        (kMaxHealthSectionBytes + kMaxHealthMemberOverheadBytes);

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
    kJsonBtField,
});

}  // namespace boot
