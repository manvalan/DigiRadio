/**
 * @file    recovery.hpp
 * @brief   Ways back to the safe (test) image without a cable.
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 *
 * Copyright 2026 Michele Bigi
 * SPDX-License-Identifier: Apache-2.0
 *
 * @author  Michele Bigi
 * @date    2026-12-20
 */

#pragma once

#include "core/ISecureStore.hpp"

#include "esp_partition.h"

namespace recovery {

/**
 * @brief    checkBootButton — first thing in the production app_main.
 *
 * Watches BOOT (GPIO61) for 5 s after start. Held for 3 s, the other OTA
 * slot becomes the boot partition and the chip restarts, if that slot
 * holds a safe image. BOOT held while RESET
 * is released still enters the ROM download mode, as before: the user
 * releases RESET first, then holds BOOT.
 */
void checkBootButton();

/**
 * @brief    adoptSafeModeWifi — copy the home Wi-Fi the safe image joined.
 *
 * Only when the production store has no credentials yet. The safe image
 * keeps them in the plain NVS namespace "safe_wifi" (keys ssid, pass).
 */
void adoptSafeModeWifi(core::ISecureStore& store);

/** @brief isSafeImage — true when the app in @p part is a safe build. */
bool isSafeImage(const esp_partition_t* part);

/** @brief findSafeSlot — the other OTA slot, if it holds a safe build. */
const esp_partition_t* findSafeSlot();

/**
 * @brief    restartIntoSafe — boot the safe image now.
 * @return   false (and no restart) when no safe image is found.
 */
bool restartIntoSafe();

/**
 * @brief    requestSafeRestart — select the safe slot, restart in 1 s.
 * @return   false when no safe image is found (nothing changes).
 */
bool requestSafeRestart();

/** @brief otaTargetIsProtected — OtaService guard: never overwrite safe. */
bool otaTargetIsProtected(const void* partition);

} // namespace recovery
