// uses-cert: stamp-file GOLD E1A4-F7C7-8D73-90E3
/// @file
/// Limits of the health sections and the names they cannot take.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "boot/json_constants.hpp"
#include "boot/power_save_json_constants.hpp"

namespace boot {

/// Most sections the health card accepts.
constexpr std::size_t kMaxHealthSections = 15;

/// Longest value of a section, in bytes.
constexpr std::size_t kMaxHealthSectionBytes = 512;

/// Containers a section value may have open at once.
constexpr std::uint8_t kMaxSectionValueDepth = 4;

/// Members of one container of a section value. Its length is the tighter
/// bound: a value of this many bytes cannot hold as many members.
constexpr std::uint16_t kMaxSectionValueMembers = kMaxHealthSectionBytes;

/// Longest name of a section, in bytes.
constexpr std::size_t kMaxHealthSectionNameBytes = 32;

/// Characters the name of a section can hold.
constexpr std::string_view kSectionNameAlphabet =
    "abcdefghijklmnopqrstuvwxyz0123456789_";

/// Longest firmware name of the build the body limit accounts for.
constexpr std::size_t kMaxHealthFirmwareBytes = 64;

/// Longest image version: the field of the ESP-IDF app descriptor.
constexpr std::size_t kMaxHealthImageVersionBytes = 32;

/// Share of the body for the card, with every value at its longest.
constexpr std::size_t kMaxHealthCardBytes = 704;

/// Share of the body for the members of the app, at their longest.
constexpr std::size_t kMaxHealthAppBytes = 256;

/// Text around the value of a section counted by the body limit: twice the
/// longest name, its two quotes, the colon and the comma. No name needs
/// escaping (kSectionNameAlphabet), so the second name length is headroom
/// that keeps the planned body limit.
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

/// Names no section can take: the members the card already has. "radio"
/// and "bt" are free: their chapters register them as sections.
constexpr auto kReservedHealthNames = std::to_array<std::string_view>({
    kJsonFirmwareField,
    kJsonSlotField,
    kJsonSlotContentField,
    kJsonUptimeField,
    kJsonWifiField,
    kJsonWifiStateField,
    kJsonWifiOriginField,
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
    kJsonPowerSaveField,
    kJsonRoamMovesField,
    kJsonRoamErrorField,
    kJsonBleField,
    kJsonNetworkField,
    kJsonStatusField,
    kJsonFwField,
    kJsonSerialField,
    kJsonEui64Field,
    kJsonChipsField,
});

}  // namespace boot
