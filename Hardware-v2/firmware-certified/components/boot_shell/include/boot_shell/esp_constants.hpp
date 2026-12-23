// uses-cert: stamp-file GOLD 25B8-698C-CDF3-A6FA
/// @file
/// Values of the ESP-IDF interface the boot shell depends on: result codes,
/// partition subtypes and the reset-cause table size.
#pragma once

#include <cstddef>
#include <cstdint>

namespace boot_shell {

/// Result code of a successful ESP-IDF call (ESP_OK).
constexpr std::int32_t kEspOk = 0;

/// Result code of an allocation that found no memory (ESP_ERR_NO_MEM).
constexpr std::int32_t kEspErrNoMem = 0x101;

/// Result code of a call made in the wrong state (ESP_ERR_INVALID_STATE):
/// for the network start it means "already started".
constexpr std::int32_t kEspErrInvalidState = 0x103;

/// Result code of an operation that waited its whole time (ESP_ERR_TIMEOUT).
constexpr std::int32_t kEspErrTimeout = 0x107;

/// Result code of a Wi-Fi call the radio cannot take now, as a scan while it
/// is joining or already scanning (ESP_ERR_WIFI_STATE).
constexpr std::int32_t kEspErrWifiState = 0x3006;

/// Result code of a lookup that finds nothing (ESP_ERR_NOT_FOUND).
constexpr std::int32_t kEspErrNotFound = 0x105;

/// Result code of an NVS lookup that finds nothing: a namespace or a key that
/// was never written (ESP_ERR_NVS_NOT_FOUND, ESP_ERR_NVS_BASE + 2). NVS has
/// its own code, so it is never compared with kEspErrNotFound.
constexpr std::int32_t kEspErrNvsNotFound = 0x1102;

/// Result code of an NVS read whose buffer is too small for the stored value
/// (ESP_ERR_NVS_INVALID_LENGTH). It is how an over-long stored text shows.
constexpr std::int32_t kEspErrNvsInvalidLength = 0x110B;

/// Bytes of the SSID field of the ESP-IDF station configuration, terminator
/// included (its array holds 32 bytes).
constexpr std::size_t kIdfSsidFieldBytes = 32;

/// Bytes of the hardware address of a Wi-Fi node in ESP-IDF.
constexpr std::size_t kIdfBssidBytes = 6;

/// Bytes of the passphrase field of the ESP-IDF station configuration,
/// terminator included (its array holds 64 bytes).
constexpr std::size_t kIdfPasswordFieldBytes = 64;

/// Image state code of an image awaiting its first confirm
/// (ESP_OTA_IMG_PENDING_VERIFY).
constexpr std::int32_t kEspOtaImgPendingVerify = 1;

/// Image state code of an image that has been confirmed (ESP_OTA_IMG_VALID).
constexpr std::int32_t kEspOtaImgValid = 2;

/// Image state code of an image not booted yet (ESP_OTA_IMG_NEW).
constexpr std::int32_t kEspOtaImgNew = 0;

/// Image state code of an image that failed its trial
/// (ESP_OTA_IMG_INVALID).
constexpr std::int32_t kEspOtaImgInvalid = 3;

/// Image state code of an image whose trial was never completed
/// (ESP_OTA_IMG_ABORTED).
constexpr std::int32_t kEspOtaImgAborted = 4;

/// Image state code of an image with no trial state (ESP_OTA_IMG_UNDEFINED,
/// all bits set in the OTA data).
constexpr std::int32_t kEspOtaImgUndefined =
    static_cast<std::int32_t>(0xFFFFFFFFU);

/// Result code of a generic failure (ESP_FAIL).
constexpr std::int32_t kEspFail = -1;

/// Result code of an HTTP client call that waited its whole time
/// (ESP_ERR_HTTP_EAGAIN).
constexpr std::int32_t kEspErrHttpEagain = 0x7007;

/// Result code of a FreeRTOS call that started what it was asked (pdPASS).
constexpr std::int32_t kFreeRtosPass = 1;

/// Host of the loopback probe: the board probes its own HTTP server.
constexpr char kLoopbackHost[] = "127.0.0.1";

/// Bytes of the text of an IPv4 address, terminator included.
constexpr std::size_t kIpv4TextBytes = 16;

/// Partition reference that means "no partition" (a null partition pointer).
constexpr std::uintptr_t kNoPartitionRef = 0;

/// Partition subtype of the first OTA application slot (ota_0). Slot i has
/// the subtype kFirstOtaSubtype plus i.
constexpr std::uint8_t kFirstOtaSubtype = 0x10;

/// Number of raw reset codes the chip can report, from 0 to the last one
/// (ESP_RST_SDIO included).
constexpr std::int32_t kChipResetCodeCount = 11;

}  // namespace boot_shell
