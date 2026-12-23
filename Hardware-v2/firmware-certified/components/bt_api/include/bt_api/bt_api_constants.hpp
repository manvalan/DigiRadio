// uses-cert: stamp-file GOLD AB5E-1099-B628-19C3
/// @file
/// Values of the adapters of the Bluetooth output.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/ids.hpp"

namespace bt_api {

/// Key of the saved speaker in its namespace.
constexpr char kSpeakerKey[] = "speaker";

/// Version of the stored blob: [version][address][length][name].
constexpr std::uint8_t kSpeakerBlobVersion = 1;

/// Longest name stored, in bytes: the Bluetooth limit.
constexpr std::size_t kSpeakerNameMax = 248;

/// Bytes before the name: version, address and length.
constexpr std::size_t kSpeakerHeaderBytes =
    core::MacAddressTag::kLength + 2;

/// Longest blob.
constexpr std::size_t kSpeakerBlobMax =
    kSpeakerHeaderBytes + kSpeakerNameMax;

}  // namespace bt_api
