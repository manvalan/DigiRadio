// uses-cert: stamp-file GOLD 2025-9DBF-5DAD-8A7F
/// @file
/// Safeload of a parameter longer than one safeload.
#pragma once

#include <cstdint>
#include <expected>
#include <span>

#include "dsp/cell_address.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/safeload_writer.hpp"

namespace dsp {

/// Writes the words from `first` on, kSafeloadMaxWords at a time. The core
/// sees a part-written table between safeloads, so the caller mutes around
/// it. The first failure ends it.
[[nodiscard]] std::expected<void, DspError> writeTable(SafeloadWriter& writer,
    CellAddress first, std::span<const std::int32_t> words);

}  // namespace dsp
