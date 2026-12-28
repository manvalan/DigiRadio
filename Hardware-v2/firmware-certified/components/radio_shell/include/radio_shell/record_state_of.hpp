// uses-cert: stamp-file GOLD AD11-E4D5-6AFC-4313
/// @file
/// What a failed NVS read says about a calibration record.
#pragma once

#include "boot_shell/nvs_blob_store.hpp"
#include "radio/xtal_record.hpp"

namespace radio_shell {

/// Corrupt for a blob longer than its record, Unreadable otherwise.
[[nodiscard]] radio::RecordState recordStateOf(
    boot_shell::BlobError error) noexcept;

}  // namespace radio_shell
