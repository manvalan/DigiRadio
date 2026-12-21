// uses-cert: stamp-file GOLD FE73-572B-44D2-979F
/// @file
/// The fixed list of the peripheral checks, their names and the sizes of a
/// reading. This file holds values only. The Wi-Fi is not listed: it is a
/// boot::CheckId of the boot self-test.
#pragma once

#include <array>
#include <cstddef>

namespace diag {

/// Every peripheral the board must check before an image is confirmed.
enum class PeripheralCheck {
    Charger,
    Gauge,
    FlashU3,
    FlashU7,
    Eui64,
    Dsp,
    Radio,
    Bt,
    Si4684Store
};

/// Number of expected checks. Changing the list must change this value too.
inline constexpr std::size_t kPeripheralCheckCount = 9;

/// Every expected check, in the order it is reported.
inline constexpr std::array kExpectedChecks = {
    PeripheralCheck::Charger, PeripheralCheck::Gauge,
    PeripheralCheck::FlashU3, PeripheralCheck::FlashU7,
    PeripheralCheck::Eui64,   PeripheralCheck::Dsp,
    PeripheralCheck::Radio,   PeripheralCheck::Bt,
    PeripheralCheck::Si4684Store};

static_assert(kExpectedChecks.size() == kPeripheralCheckCount,
              "a check was added or removed: review the list");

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

/// Names of the checks, indexed by PeripheralCheck.
inline constexpr std::array<const char*, kPeripheralCheckCount>
    kPeripheralCheckNames = {kChargerName, kGaugeName, kFlashU3Name,
                             kFlashU7Name, kEui64Name, kDspName,
                             kRadioName,   kBtName,    kSi4684StoreName};

/// Bytes of the detail of a reading, the terminating NUL included.
inline constexpr std::size_t kDetailSize = 48;

/// Detail of the reading of a check that nothing registered.
inline constexpr char kNotRegisteredDetail[] = "not_registered";

/// Name of the extra check reported after a refused registration.
inline constexpr char kRegistryName[] = "registry";

/// Detail of that extra check.
inline constexpr char kRegistryErrorDetail[] = "registry_error";

}  // namespace diag
