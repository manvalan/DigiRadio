// uses-cert: stamp-file GOLD 5AF8-2512-A2EE-50E3
/// @file
/// The fixed list of the peripheral checks, their names and the sizes of a
/// reading. This file holds values only. The Wi-Fi is not listed: it is a
/// boot::CheckId of the boot self-test.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace diag {

/// Every peripheral the board checks; CheckRole says which of them must
/// pass before an image is confirmed.
/// FlashU7 sits on the NVSPI of the Si4684: the radio service registers it
/// and reads it through the tuner, read only and only with the analog domain
/// powered; with the domain off it is NotRun.
enum class PeripheralCheck {
    Charger,
    Gauge,
    FlashU3,
    FlashU7,
    Eui64,
    Dsp,
    Radio,
    Bt,
    Si4684Store,
    AnalogGate,
    Battery,
    Filesystem
};

/// What a check weighs on the confirm of an image. A Required one must
/// pass; an Informative one is only reported, with its true outcome.
enum class CheckRole { Required, Informative };

/// Number of expected checks. Changing the list must change this value too.
inline constexpr std::size_t kPeripheralCheckCount = 12;

/// Every check there is, in the order it is reported; expectedChecks() says
/// which of them are expected at one start.
inline constexpr std::array kExpectedChecks = {
    PeripheralCheck::Charger, PeripheralCheck::Gauge,
    PeripheralCheck::FlashU3, PeripheralCheck::FlashU7,
    PeripheralCheck::Eui64,   PeripheralCheck::Dsp,
    PeripheralCheck::Radio,   PeripheralCheck::Bt,
    PeripheralCheck::Si4684Store, PeripheralCheck::AnalogGate,
    PeripheralCheck::Battery,    PeripheralCheck::Filesystem};

static_assert(kExpectedChecks.size() == kPeripheralCheckCount,
              "a check was added or removed: review the list");

/// Role of each check, indexed by PeripheralCheck. Only FlashU7 is
/// Informative: the radio does not use U7.
inline constexpr std::array<CheckRole, kPeripheralCheckCount>
    kPeripheralCheckRoles = {
        CheckRole::Required, CheckRole::Required,
        CheckRole::Required, CheckRole::Informative,
        CheckRole::Required, CheckRole::Required,
        CheckRole::Required, CheckRole::Required,
        CheckRole::Required, CheckRole::Required,
        CheckRole::Required, CheckRole::Required};

/// Name of the charger check.
inline constexpr char kChargerName[] = "charger";
/// Name of the fuel gauge check.
inline constexpr char kGaugeName[] = "gauge";
/// Name of the check of the flash U3.
inline constexpr char kFlashU3Name[] = "flash_u3";
/// Name of the check of the flash U7.
inline constexpr char kFlashU7Name[] = "flash_u7";
/// Name of the check of the factory identifier.
inline constexpr char kEui64Name[] = "eui64";
/// Name of the DSP check.
inline constexpr char kDspName[] = "dsp";
/// Name of the radio tuner check.
inline constexpr char kRadioName[] = "radio";
/// Name of the Bluetooth module check.
inline constexpr char kBtName[] = "bt";
/// Name of the check of the stored tuner images.
inline constexpr char kSi4684StoreName[] = "si4684_store";

/// Name of the check of bootSafe(), which turns the analog domain off.
inline constexpr char kAnalogGateName[] = "analog_gate";
/// Name of the check of the battery faults of the charger.
inline constexpr char kBatteryName[] = "battery";
/// Name of the check of the volume of the filesystem, which only an image
/// that composes it expects.
inline constexpr char kFilesystemName[] = "filesystem";
/// Names of the checks, indexed by PeripheralCheck.
inline constexpr std::array<const char*, kPeripheralCheckCount>
    kPeripheralCheckNames = {kChargerName, kGaugeName, kFlashU3Name,
                             kFlashU7Name, kEui64Name, kDspName,
                             kRadioName,   kBtName,    kSi4684StoreName,
                             kAnalogGateName, kBatteryName,
                             kFilesystemName};

/// Name of the NVS check of the boot self-test.
inline constexpr char kNvsName[] = "nvs";
/// Name of the Wi-Fi check.
inline constexpr char kWifiName[] = "wifi";
/// Name of the check of the HTTP server over loopback.
inline constexpr char kHttpLoopbackName[] = "http_loopback";
/// Name of the check of the watched tasks.
inline constexpr char kTaskHeartbeatName[] = "task_heartbeat";
/// Name of the check of the write of the boot loop guard.
inline constexpr char kGuardWriteName[] = "guard_write";
/// Name of the check of the slot of the safe image.
inline constexpr char kSafeSlotName[] = "safe_slot";

/// Name of the summary of the peripheral checks, boot::CheckId::Peripherals.
inline constexpr char kPeripheralsName[] = "peripherals";

/// Names of the boot self-test checks, indexed by boot::CheckId; Peripherals,
/// the last one, has no entry.
inline constexpr std::array kBootCheckNames = {
    kNvsName,           kWifiName,       kHttpLoopbackName,
    kTaskHeartbeatName, kGuardWriteName, kSafeSlotName};

/// How long a pass of the charger, the gauge and the battery counts, in ms:
/// three periods of the power poll.
inline constexpr std::uint32_t kPowerMaxAgeMs = 3000;
/// How long a pass of U3, U7, the identity and the stored tuner images
/// counts, in ms: three periods of their reading.
inline constexpr std::uint32_t kIdentityMaxAgeMs = 180000;
/// How long a pass of the DSP, the radio and the Bluetooth counts, in ms.
inline constexpr std::uint32_t kLiveMaxAgeMs = 3000;

/// Maximum age of a pass, indexed by PeripheralCheck; empty for a pass that
/// does not expire, as bootSafe() is done once.
inline constexpr std::array<std::optional<std::uint32_t>,
                            kPeripheralCheckCount>
    kPeripheralMaxAgesMs = {
        kPowerMaxAgeMs,    kPowerMaxAgeMs,    kIdentityMaxAgeMs,
        kIdentityMaxAgeMs, kIdentityMaxAgeMs, kLiveMaxAgeMs,
        kLiveMaxAgeMs,     kLiveMaxAgeMs,     kIdentityMaxAgeMs,
        std::nullopt,      kPowerMaxAgeMs,    std::nullopt};

/// Detail of the cached reading of a check before its first outcome.
inline constexpr char kNotReadDetail[] = "not_read";

/// Detail of a passed reading.
inline constexpr char kOkDetail[] = "ok";

/// Detail of the reading of a check that is not expected at this start.
inline constexpr char kNotExpectedDetail[] = "not_expected";

/// Detail of a pass that carries no instant.
inline constexpr char kNoTimeDetail[] = "no_time";

/// Detail of a pass older than its maximum age.
inline constexpr char kStaleDetail[] = "stale";

/// Bytes of the detail of a reading, the terminating NUL included.
inline constexpr std::size_t kDetailSize = 48;

/// Detail of the reading of a check that nothing registered.
inline constexpr char kNotRegisteredDetail[] = "not_registered";

/// Name of the extra check reported after a refused registration.
inline constexpr char kRegistryName[] = "registry";

/// Detail of that extra check.
inline constexpr char kRegistryErrorDetail[] = "registry_error";

}  // namespace diag
