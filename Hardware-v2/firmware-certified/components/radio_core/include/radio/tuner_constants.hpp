// uses-cert: stamp-file GOLD 4F05-58A8-4A31-F5DB
/// @file
/// Times and sizes of the FM and DAB tuners. Nothing else in the tuners
/// holds a number.
#pragma once

#include <cstddef>
#include <cstdint>

#include "radio/dab_constants.hpp"
#include "radio/fm_constants.hpp"
#include "radio/radio_constants.hpp"

namespace radio {

/// Pause between two STC polls (legacy driver, kStcPollMs).
constexpr std::uint32_t kStcPollPeriodMs = 20;

/// Longest wait for the STC of an FM tune: the 150 ms of the card with
/// margin for the valid-channel measure. The legacy allowed 250 polls of
/// 20 ms (kStcRetries, kStcPollMs) for every tune and seek.
constexpr std::uint64_t kFmStcTimeoutMs = 500;

/// Longest wait for the STC of a DAB tune: the legacy 250 polls of 20 ms.
constexpr std::uint64_t kDabStcTimeoutMs = 5000;

/// Bytes read to poll STATUS0.
constexpr std::size_t kStcReplyBytes = kReplyLeadInBytes + kStatusBytes;

/// Bytes of a whole FM_RSQ_STATUS reply, up to MULT.
constexpr std::size_t kFmRsqReplyBytes =
    kStcReplyBytes + kFmRsqMultipathAt + 1;

/// Bytes of a whole DAB_DIGRAD_STATUS reply, up to TUNE_INDEX.
constexpr std::size_t kDigradReplyBytes =
    kStcReplyBytes + kDigradPayloadBytes;

}  // namespace radio
