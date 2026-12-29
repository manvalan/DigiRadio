// uses-cert: stamp-file GOLD 2734-B7FE-D000-C616
/// @file
/// Constants used only by the boot-shell host tests: byte patterns, image
/// offsets and the ESP-IDF error codes the fakes return.
#pragma once

#include <string_view>

#include <array>
#include <cstddef>
#include <cstdint>

#include "boot/slot_info.hpp"
#include "core/ids.hpp"
#include "core/quantity.hpp"

namespace boot_shell_test {

/// ESP-IDF code of an invalid argument (ESP_ERR_INVALID_ARG).
constexpr std::int32_t kEspErrInvalidArg = 0x102;

/// ESP-IDF code of an invalid state (ESP_ERR_INVALID_STATE).
constexpr std::int32_t kEspErrInvalidState = 0x103;

/// ESP-IDF code of a command the Wi-Fi driver refuses in its present state
/// (ESP_ERR_WIFI_STATE), such as new settings while it is joining.
constexpr std::int32_t kEspErrWifiState = 0x3007;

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
constexpr core::Size<core::bytes> kTestImageBytes{1024};

/// Offset of a safe marker that lies well inside the scanned part.
constexpr std::size_t kMarkerMidOffset = 100000;

/// Offset of a safe marker just past the first three megabytes of a slot.
constexpr std::size_t kPastThreeMegabytesOffset = 0x300000;

/// Bytes of the safe marker that fall into the first block of a split.
constexpr std::size_t kMarkerSplitHeadBytes = 3;

/// Slot index past the end of the OTA slots.
constexpr std::uint8_t kOutOfRangeSlot = 5;

/// Slot the running firmware is started from in the fixtures.
constexpr std::uint8_t kRunningSlotIndex = 0;

/// The other OTA slot, the one a test writes or describes.
constexpr std::uint8_t kOtherSlotIndex = 1;

/// The same slots as the typed interfaces take them.
constexpr boot::SlotNumber kRunningSlot{kRunningSlotIndex};
constexpr boot::SlotNumber kOtherSlot{kOtherSlotIndex};
constexpr boot::SlotNumber kMissingSlot{kOutOfRangeSlot};

/// A count value that differs from the defaults, read back in the tests.
constexpr std::uint8_t kStoredCount = 3;

/// Digest of the image that runs in the history tests.
constexpr core::Sha256Digest kImageDigest{
    std::array<std::uint8_t, core::Sha256Tag::kLength>{0x1A}};

/// Digest of the image an update installs.
constexpr core::Sha256Digest kNewImageDigest{
    std::array<std::uint8_t, core::Sha256Tag::kLength>{0x2B}};

/// NVS entries of the counter and of its image, as the fake names them.
constexpr char kStoredCountEntry[] = "boot_guard/abn";
constexpr char kStoredImageEntry[] = "boot_guard/abn_img";

/// Image state the OTA API reports for a new, never booted image.
constexpr std::int32_t kEspOtaImgNew = 0;

/// Image state the OTA API reports for an image awaiting its first confirm.
constexpr std::int32_t kEspOtaImgPendingVerify = 1;

/// Image state the OTA API reports for an image that has been confirmed.
constexpr std::int32_t kEspOtaImgValid = 2;

/// Image state the OTA API reports for an image that was marked invalid.
constexpr std::int32_t kEspOtaImgInvalid = 3;

/// Image state the OTA API reports for an image whose boot was aborted.
constexpr std::int32_t kEspOtaImgAborted = 4;

/// Image state the OTA API reports when the state is undefined (0xFFFFFFFF).
constexpr std::int32_t kEspOtaImgUndefined = -1;

/// Chip reset codes of a software restart and of a panic.
constexpr std::int32_t kChipSoftwareReset = 3;
constexpr std::int32_t kChipPanicReset = 4;

/// Chip reset code that the table does not define.
constexpr std::int32_t kUnknownChipCode = 42;

/// Chip reset code that is negative and so outside the table.
constexpr std::int32_t kNegativeChipCode = -1;

/// Pin level that the BOOT button reads when it is released.
constexpr std::uint8_t kReleasedLevel = 1;

/// Network name used by the Wi-Fi tests as a valid stored value.
constexpr char kTestSsid[] = "test-ssid";

/// Network of a second save from the page, made after the first one.
constexpr char kNewerTestSsid[] = "newer-test-ssid";

/// Passphrase used by the Wi-Fi tests as a valid stored value.
constexpr char kTestPassphrase[] = "fake-pass-for-tests";

/// Address the station reports once it has joined, in the tests.
constexpr char kTestAddress[] = "192.168.1.20";

/// Number of routes the HTTP server registers: health, upload, recovery,
/// maintenance, consent and the two Bluetooth commands.
constexpr std::size_t kBootRouteCount = 7;

/// Positions of the Bluetooth routes among the registered routes.
constexpr std::size_t kBtStatusRouteIndex = 5;
constexpr std::size_t kBtPairRouteIndex = 6;

/// Position of the maintenance route among the registered routes.
constexpr std::size_t kMaintenanceRouteIndex = 3;

/// Position of the consent route among the registered routes.
constexpr std::size_t kConsentRouteIndex = 4;

/// Path of the extra maintenance route in the server tests.
constexpr char kMaintenancePath[] = "/api/maintenance/test-route";

/// Body of a maintenance request: a password in JSON.
constexpr char kMaintenanceBody[] = "{\"password\":\"correct-horse\"}";

/// Number of loopback probes the repeated-GET test sends.
constexpr std::size_t kRepeatedProbes = 1000;

/// Number of failed joins the backoff test observes in a row.
constexpr std::size_t kBackoffSteps = 8;

/// Ticks a test makes inside one wait of the backoff.
constexpr std::size_t kRounds = 10;

/// Size of a deliberately small read buffer, so that a body needs blocks.
constexpr std::size_t kTinyBlockBytes = 2;

/// Body of the request that the body-reader test streams in blocks.
constexpr char kStreamedBody[] = "abcde";

/// Uptime the timing fakes report in the adapter tests, in milliseconds.
constexpr core::Delay<core::ms> kSampleUptime{1234};

/// Microseconds below one whole millisecond, which the clock must drop.
constexpr std::uint64_t kSubMillisecondMicros = 999;

/// Delay the adapter tests ask for, in milliseconds.
constexpr core::Delay<core::ms> kSampleDelay{20};

/// Stack size the task tests ask for, in words.
constexpr std::uint32_t kSampleStackWords = 2048;

/// Stack the confirm task keeps until it is measured on the board, in bytes.
constexpr std::uint32_t kExpectedConfirmStackBytes = 10240;

/// Priority the task tests ask for.
constexpr std::uint32_t kSamplePriority = 3;

/// Timeline step of the confirm task tests, in milliseconds (one period).
constexpr std::uint32_t kConfirmPeriodsForWindow = 600;

/// Extra periods the confirm task tests run after the window.
constexpr std::size_t kExtraPeriods = 5;

/// Distance below 2^32 ms at which the long-uptime tests start.
constexpr core::Delay<core::ms> kWrapMargin{500};

/// Milliseconds a 32-bit uptime can count before it wraps (2^32).
constexpr core::Delay<core::ms> kThirtyTwoBitRange{4294967296};

/// A time far past every wait of the station, in ms.
constexpr core::Delay<core::ms> kFarFuture{1000000};

/// Joins seen after the first one and two refused retries.
constexpr std::size_t kJoinsAfterTwoRetries = 3;

/// Period of the periodic task of the tests, in ms.
constexpr core::Delay<core::ms> kTestPeriod{1000};

/// Periods the periodic task tests run.
constexpr std::size_t kTestPeriods = 3;

/// Stack of the periodic task of the tests, in words.
constexpr std::uint32_t kTestStackWords = 2048;

/// Priority of the periodic task of the tests.
constexpr std::uint32_t kTestPriority = 4;

/// Name of the periodic task of the tests.
constexpr char kTestTaskName[] = "test_task";

/// Bytes of the blob of the NVS blob tests, and of a buffer larger than it.
constexpr std::size_t kTestBlobBytes = 5;
constexpr std::size_t kTestBufferBytes = 8;


/// Describes each of the two concurrent readers of the slot table makes.
constexpr int kReaderRounds = 20;

/// Longest the reader of the safe slot waits for the other reader, in ms.
/// A table that lets one reader in at a time makes it wait all of it.
constexpr std::uint32_t kInterleaveWaitMs = 2000;

/// Body of the chunked answer tests and the size of its blocks.
constexpr std::string_view kChunkedBody = "abcde";
constexpr core::Size<core::bytes> kStreamBlockBytes{2};
/// Bytes of the SSID and passphrase fields of the driver settings.
constexpr std::size_t kSsidFieldBytes = 32;
constexpr std::size_t kPassphraseFieldBytes = 64;

/// Value of a field byte that no copy has written.
constexpr std::uint8_t kUnwrittenByte = 170;

/// Step of the ticks of the station plan tests, in milliseconds.
constexpr std::uint32_t kPlanStepMs = 1000;

/// Past the grace and the first backoff: one retry has been made.
constexpr std::uint32_t kPlanFirstRetryMs = 22000;

/// Long enough for several retries.
constexpr std::uint32_t kPlanLongMs = 200000;

/// An address of the station.
constexpr char kPlanAddress[] = "192.168.1.20";

/// HTTP sessions the device server must keep open at the same time.
constexpr std::uint16_t kExpectedHttpSessions = 10;

/// Connections the device server must let wait to be accepted.
constexpr std::uint16_t kExpectedHttpBacklog = 5;

/// lwIP sockets sdkconfig.defaults gives the firmware.
constexpr std::size_t kExpectedLwipSockets = 16;

/// Sockets the ESP-IDF server takes besides its sessions (httpd_main.c).
constexpr std::size_t kExpectedServerReservedSockets = 3;

/// Sockets left free for the clients of the device.
constexpr std::size_t kExpectedFreeClientSockets = 3;

}  // namespace boot_shell_test
