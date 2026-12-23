// uses-cert: stamp-file GOLD 91DE-173A-2F40-F14D
/// @file
/// Values of the access point of the production firmware.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/constants.hpp"
#include "core/quantity.hpp"

namespace setup_ap {

/// Start of the network name, the same as the BLE maintenance name.
constexpr char kApSsidPrefix[] = "DigiRadio-";

/// Last bytes of the address that end the name.
constexpr std::size_t kApSsidMacBytes = 2;

/// Characters of one byte written in hexadecimal.
constexpr std::size_t kHexDigitsPerByte = 2;

/// Characters of the network name.
constexpr std::size_t kApSsidChars =
    sizeof(kApSsidPrefix) - 1 + kApSsidMacBytes * kHexDigitsPerByte;

/// Bits of one hexadecimal digit.
constexpr std::size_t kDigitBits = core::kByteBits / kHexDigitsPerByte;

/// Mask of the lower hexadecimal digit of a byte.
constexpr std::uint8_t kLowDigitMask = 0x0F;

/// Time without the home network after which the access point opens, when
/// credentials are stored: five joins of the station fit in it, and a router
/// that restarts has time to come back.
constexpr core::Delay<core::ms> kApOpenAfter{120000};

/// Time the access point stays open once the radio is on the network, so
/// that the answer of the save reaches the phone.
constexpr core::Delay<core::ms> kApLinger{30000};

/// Longest time the access point may stay open on a connected radio.
constexpr core::Delay<core::ms> kApLingerLimit{60000};

/// Wait before opening again after a failure.
constexpr core::Delay<core::ms> kApRetryAfter{30000};

/// Most devices joined to the access point at once.
constexpr std::uint8_t kApMaxClients = 2;

/// Channel the access point starts on; the station moves it to its own.
constexpr std::uint8_t kApInitialChannel = 1;

static_assert(kApLinger < kApLingerLimit,
              "the access point closes within the required time");

}  // namespace setup_ap
