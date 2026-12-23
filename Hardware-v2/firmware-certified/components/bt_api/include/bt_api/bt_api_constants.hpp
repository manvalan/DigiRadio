// uses-cert: stamp-file GOLD 5565-F605-D743-8E86
/// @file
/// Values of the adapters of the Bluetooth output.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/ids.hpp"
#include "core/quantity.hpp"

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

/// Step of the waits of an adapter: never longer.
constexpr core::Delay<core::ms> kClientStep{100};

/// Longest listening asked to the module.
constexpr core::Delay<core::s> kInquiryMax{45};

/// Longest wait for a search, whatever the deadline of the port.
constexpr core::Delay<core::ms> kScanWaitMax{65000};

/// Longest wait for a connection, to answer under the 90 s of the app, and
/// the time the order itself is given.
constexpr core::Delay<core::ms> kConnectWaitMax{85000};
constexpr core::Delay<core::ms> kConnectBudget{80000};

/// Longest wait for the removal of a pairing: it holds the server task.
constexpr core::Delay<core::ms> kForgetWait{7000};

}  // namespace bt_api
