// uses-cert: stamp-file GOLD DD60-B003-41A1-1334
/// @file
/// Times and sizes of the FM and DAB tuners. Nothing else in the tuners
/// holds a number.
#pragma once

#include <cstddef>
#include <cstdint>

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

}  // namespace radio
