// uses-cert: stamp-file GOLD 5C38-3ACC-FEA6-FB52
/// @file
/// Times and sizes of the FM and DAB tuners. Nothing else in the tuners
/// holds a number.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"
#include "radio/dab_constants.hpp"
#include "radio/fm_constants.hpp"
#include "radio/radio_constants.hpp"

namespace radio {

/// Pause between two STC polls (legacy driver, kStcPollMs).
constexpr core::Delay<core::ms> kStcPollPeriod{20};

/// Longest wait for the STC of an FM tune: the 150 ms of the card with
/// margin for the valid-channel measure. The legacy allowed 250 polls of
/// 20 ms (kStcRetries, kStcPollMs) for every tune and seek.
constexpr core::Delay<core::ms> kFmStcTimeout{500};

/// Longest wait for the STC of a DAB tune: the legacy 250 polls of 20 ms.
constexpr core::Delay<core::ms> kDabStcTimeout{5000};

/// Bytes read to poll STATUS0.
constexpr std::size_t kStcReplyBytes = kReplyLeadInBytes + kStatusBytes;

/// Bytes of a whole FM_RSQ_STATUS reply, up to MULT.
constexpr std::size_t kFmRsqReplyBytes =
    kStcReplyBytes + kFmRsqMultipathAt + 1;

/// Bytes of a whole FM_ACF_STATUS reply, up to RESP10.
constexpr std::size_t kFmAcfReplyBytes =
    kStcReplyBytes + kFmAcfPayloadBytes;

/// Bytes of a whole DAB_DIGRAD_STATUS reply, up to TUNE_INDEX.
constexpr std::size_t kDigradReplyBytes =
    kStcReplyBytes + kDigradPayloadBytes;

/// Bytes read of a DAB_GET_EVENT_STATUS reply.
constexpr std::size_t kEventReplyBytes =
    kStcReplyBytes + kEventPayloadBytes;

/// Bytes read of a DAB_GET_ENSEMBLE_INFO reply.
constexpr std::size_t kEnsembleReplyBytes =
    kStcReplyBytes + kEnsemblePayloadBytes;

/// Bytes read to see SIZE, the first field of the service list.
constexpr std::size_t kListSizeReplyBytes =
    kStcReplyBytes + kListSizeFieldBytes;

/// Buffer of the service list reply: the most the transport reads in one
/// transfer. A list whose SIZE does not fit is refused (BadReply); 32
/// services with three components each need 1160 bytes.
constexpr std::size_t kListReplyBytes =
    kHostLoadHeaderBytes + kMaxHostLoadPayload;
constexpr std::size_t kMaxReadableListBytes =
    kListReplyBytes - kStcReplyBytes;

/// ANTCAP of FM_TUNE_FREQ and DAB_TUNE_FREQ (AN649, commands 0x30 and
/// 0xB0): 0 lets the chip choose, 1 to 128 are (n - 1) * 250 fF, 31.75 pF
/// at most.
constexpr std::uint16_t kAntCapAutomatic = 0;
constexpr std::uint16_t kAntCapMax = 128;

}  // namespace radio
