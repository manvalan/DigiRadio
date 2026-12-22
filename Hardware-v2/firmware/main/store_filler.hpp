/**
 * @file    store_filler.hpp
 * @brief   Shared state of the one-shot Si4684 store filler image.
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 *
 * Copyright 2026 Michele Bigi
 * SPDX-License-Identifier: Apache-2.0
 *
 * @author  Michele Bigi
 * @date    2026-12-22
 */

#pragma once

#include "core/BlobStore.hpp"

#include <cstdint>

namespace store_filler {

enum class Phase : std::uint8_t { Waiting, Writing, Ready, Failed };

/** What GET /api/store/state reports; a copy, so reading touches nothing. */
struct Report {
    Phase phase{Phase::Waiting};
    /** "written", "already_present", "bad_image_size", "write_failed". */
    const char* result{"-"};
    /** Entries of the header verified in flash; all zero until Ready. */
    core::BlobStoreHeader header{};
    /** Seconds left before the restart; 0 while it is not scheduled. */
    std::uint32_t restartInS{0U};
};

/** Snapshot of the fill task's progress. */
[[nodiscard]] Report report();

/** True once the home network gave an address. */
[[nodiscard]] bool stationHasAddress();

/** Access point, home Wi-Fi from the safe image and the read-only GET. */
void startNetwork();

/** Lowers the radio TX power while the flash is written (less supply
 *  dip on boards without a battery), then gives the default back. */
void quietRadio();
/** Restores the default TX power after the write. */
void normalRadio();

} // namespace store_filler
