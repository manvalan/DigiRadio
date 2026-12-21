// uses-cert: stamp-file GOLD 08FE-564A-4D7B-F217
/// @file
/// Constants used only by the boot-shell host tests: byte patterns, image
/// offsets and the ESP-IDF error codes the fakes return.
#pragma once

#include <cstddef>
#include <cstdint>

namespace boot_shell_test {

/// ESP-IDF code of an invalid argument (ESP_ERR_INVALID_ARG).
constexpr std::int32_t kEspErrInvalidArg = 0x102;

/// ESP-IDF code of an invalid state (ESP_ERR_INVALID_STATE).
constexpr std::int32_t kEspErrInvalidState = 0x103;

/// ESP-IDF code of an invalid size (ESP_ERR_INVALID_SIZE).
constexpr std::int32_t kEspErrInvalidSize = 0x104;

/// ESP-IDF code of a failed flash write (a storage failure).
constexpr std::int32_t kEspErrFlashFailed = 0x1F0;

/// ESP-IDF code of a failed NVS write.
constexpr std::int32_t kEspErrNvsFailed = 0x1FF;

/// Byte that fills a production image outside its description.
constexpr std::uint8_t kFillByte = 0xA5;

/// Byte that the sink writes in its test blocks.
constexpr std::uint8_t kPayloadByte = 0x3C;

/// Byte that a blank flash partition holds.
constexpr std::uint8_t kBlankByte = 0xFF;

/// First byte of an image that carries an application description.
constexpr std::uint8_t kDescriptionByte = 0xE9;

/// Size of one block of an image sent to the sink in the tests.
constexpr std::size_t kTestBlockBytes = 512;

/// Declared size of a test image, well inside the slot capacity.
constexpr std::size_t kTestImageBytes = 1024;

/// Offset of a safe marker that lies well inside the scanned part.
constexpr std::size_t kMarkerMidOffset = 100000;

/// Bytes of the safe marker that fall into the first block of a split.
constexpr std::size_t kMarkerSplitHeadBytes = 3;

/// Slot index past the end of the OTA slots.
constexpr std::uint8_t kOutOfRangeSlot = 5;

/// Slot the running firmware is started from in the fixtures.
constexpr std::uint8_t kRunningSlotIndex = 0;

/// The other OTA slot, the one a test writes or describes.
constexpr std::uint8_t kOtherSlotIndex = 1;

/// A count value that differs from the defaults, read back in the tests.
constexpr std::uint8_t kStoredCount = 3;

/// Chip reset code that the table does not define.
constexpr std::int32_t kUnknownChipCode = 42;

/// Chip reset code that is negative and so outside the table.
constexpr std::int32_t kNegativeChipCode = -1;

/// Pin level that the BOOT button reads when it is released.
constexpr std::uint8_t kReleasedLevel = 1;

}  // namespace boot_shell_test
