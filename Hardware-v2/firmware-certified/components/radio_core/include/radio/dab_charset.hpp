// uses-cert: stamp-file GOLD D4D1-E2EC-BF3E-2668
/// @file
/// Character sets of the DAB texts (ETSI TS 101 756, table 1).
#pragma once

#include <cstdint>

#include "radio/radio_error.hpp"
#include "radio/text_constants.hpp"

namespace radio {

/// How the bytes of a DAB text are encoded.
enum class DabCharset : std::uint8_t { EbuLatin, Ucs2, Utf8 };

/// The character set of the four-bit code of a label; BadReply for the
/// reserved codes.
[[nodiscard]] RadioResult<DabCharset> makeDabCharset(
    std::uint8_t nibble) noexcept;

}  // namespace radio
