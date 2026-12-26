// uses-cert: stamp-file GOLD 338D-816C-FE3F-D19F
/// @file
/// Timing and policy values of the boot path.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/gpio_number.hpp"
#include "core/quantity.hpp"

namespace boot {

/// Length of the window after reset in which a held BOOT button selects the
/// safe image.
constexpr core::Delay<core::ms> kRecoveryWindow{5000};

/// Time BOOT must stay pressed, without a break, to pick the safe image: ten
/// seconds, because BOOT is also the on/off key of the radio (Michele,
/// 23/12). The press must start inside the recovery window; the hold may end
/// after it.
constexpr core::Delay<core::ms> kRecoveryHold{10000};

/// Hard end of the sampling of the button: the latest a press that started
/// inside the window can complete its hold.
constexpr core::Delay<core::ms> kRecoverySamplingLimit =
    kRecoveryWindow + kRecoveryHold;

static_assert(kRecoverySamplingLimit - kRecoveryWindow >= kRecoveryHold,
              "a press begun as the window closes must be able to complete");

/// Sampling period of the BOOT button during the recovery window.
constexpr core::Delay<core::ms> kButtonPoll{20};

/// Consecutive samples a level must hold before it is believed, so that
/// contact bounce does not restart or cancel the hold.
constexpr std::uint8_t kDebounceSamples = 2;

/// Level read on the BOOT pin while the button is pressed (active low).
constexpr std::uint8_t kButtonPressedLevel = 0;

/// GPIO of the BOOT button on board v2.
constexpr core::GpioNumber kBootButtonGpio = core::GpioNumber::fixed(61);

/// Abnormal resets in a row that send the device to the safe image.
constexpr std::uint8_t kMaxAbnormalResets = 3;

/// Uptime without a reset after which the boot counts as stable and the
/// abnormal resets counted before it are forgotten, confirmed or not.
constexpr core::Delay<core::s> kGuardStableUptime{600};

/// Continuous time with the analog domain on, in the current boot, before the
/// running image may be confirmed: one hour (Michele, 22/12).
constexpr core::Delay<core::s> kConfirmAnalogWindow{3600};

static_assert(kConfirmAnalogWindow >= core::Delay<core::s>{3600},
              "the confirm window must be one hour with analog on");

/// Shortest window a released image may ever have: one minute, the default
/// of ESPHome (Ricerca 3, 24/12).
constexpr core::Delay<core::s> kReleaseWindowFloor{60};

/// Continuous time with the analog domain on before an image the owner has
/// already tried may be confirmed: five minutes (Architetto, 24/12), so that
/// the checks of the audio have run on this radio.
constexpr core::Delay<core::s> kReleaseAnalogWindow{300};

static_assert(kReleaseAnalogWindow >= kReleaseWindowFloor,
              "the release window must leave the checks time to run");
static_assert(kReleaseAnalogWindow < kConfirmAnalogWindow,
              "a released image must not wait the hour of a trial");

/// Uptime after which the boot of an image under a Release consent counts as
/// stable: five minutes, so that a released image confirms after its five
/// minutes and not after the ten of the guard (Michele, 26/12: "con le altre
/// 5 minuti"). Every check must still have passed.
constexpr core::Delay<core::s> kReleaseStableUptime{300};

static_assert(kReleaseStableUptime >= kReleaseWindowFloor,
              "a released boot must hold at least the shortest window");
static_assert(kReleaseStableUptime <= kGuardStableUptime,
              "a release never waits longer than the guard");

/// Uptime after which a safe image that is still missing fails its check:
/// ten minutes, the time the safe image may take to be placed on the flash.
constexpr core::Delay<core::ms> kSafeSlotGrace{600000};

/// Period of the task that asks the boot policy whether to confirm the image.
constexpr core::Delay<core::ms> kConfirmPoll{1000};

/// Period of the self-test recheck. It is slower than the confirm poll so
/// that the checks, which read the board, do not run at every poll.
constexpr core::Delay<core::ms> kRecheckPeriod{10000};

static_assert(kRecheckPeriod >= kConfirmPoll,
              "the recheck must not run more often than the confirm poll");

/// Silence of a supervised task after which it counts as stuck.
constexpr core::Delay<core::ms> kHeartbeatTimeout{10000};

/// Number of self-test checks the boot path records, one per CheckId.
constexpr std::size_t kCheckCount = 7;

/// Number of boot tasks the heartbeat monitor can supervise at once.
constexpr std::size_t kMaxSupervisedTasks = 10;

/// Time off the network after which a board with no way in, neither the BLE
/// password nor the access point secret, leaves for the safe image.
constexpr core::Delay<core::ms> kNoAccessPathSafeDelay{120000};

/// Short pause between the reply to a restart request and the reboot.
constexpr core::Delay<core::ms> kRestartDelay{1000};

/// Bytes of the factory identifier of the EEPROM U1, an EUI-64.
constexpr std::size_t kEui64Bytes = 8;

/// Bytes of the EUI-48 the legacy firmware reads at address 0xFA of the
/// EEPROM: the last bytes of the EUI-64, which starts at 0xF8.
constexpr std::size_t kEui48Bytes = 6;

/// First byte of the EUI-64 that belongs to the legacy serial number.
constexpr std::size_t kSerialEuiOffset = kEui64Bytes - kEui48Bytes;

/// Serial number of an EEPROM that was not read, as the legacy firmware.
constexpr char kSerialUnknown[] = "unknown";

/// Bytes of the SHA-256 of the ELF file in the app descriptor.
constexpr std::size_t kElfSha256Bytes = 32;

/// Hexadecimal digits of the ELF SHA-256 shown in fw.
constexpr std::size_t kFwShaDigits = 8;

/// The fw member is "<version>+<first kFwShaDigits of the ELF SHA-256>",
/// in lower case as ESP-IDF prints it. A piece that was not read is left
/// out, the separator going with the SHA: "<version>", "+<sha>" or "".
constexpr char kFwShaSeparator = '+';

/// Value of every byte of an erased memory.
constexpr std::uint8_t kErasedByte = 0xFF;

/// Digits of the serial number and of the EUI-64, upper case as the legacy.
constexpr char kSerialHexDigits[] = "0123456789ABCDEF";

}  // namespace boot
