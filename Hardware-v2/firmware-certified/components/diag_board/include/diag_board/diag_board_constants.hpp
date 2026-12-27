// uses-cert: stamp-file GOLD 62FA-6172-451A-0C40
/// @file
/// Words of the checks of the board. This file holds values only.
#pragma once

#include <array>
#include <cstdint>
#include <limits>

#include "core/quantity.hpp"
#include "storage/jedec_id.hpp"

namespace diag {

/// Detail of a failed bootSafe(), indexed by platform::PlatformError.
inline constexpr std::array kBootSafeDetails = {
    "bootsafe_timeout",         "bootsafe_nack",
    "bootsafe_busy",            "bootsafe_bad_argument",
    "bootsafe_not_powered",     "bootsafe_driver",
    "bootsafe_ota_in_progress", "bootsafe_wrong_device",
    "bootsafe_write_protected", "bootsafe_charger_not_identified",
    "bootsafe_battery_critical",
    "bootsafe_restart_pending",
    "bootsafe_denied"};

/// Detail of a failed safe charge configuration, indexed by
/// platform::PlatformError.
inline constexpr std::array kSafeConfigDetails = {
    "safe_config_timeout",         "safe_config_nack",
    "safe_config_busy",            "safe_config_bad_argument",
    "safe_config_not_powered",     "safe_config_driver",
    "safe_config_ota_in_progress", "safe_config_wrong_device",
    "safe_config_write_protected", "safe_config_charger_not_identified",
    "safe_config_battery_critical",
    "safe_config_restart_pending",
    "safe_config_denied"};

/// Detail of a chip whose bus was not opened.
inline constexpr char kBusUnavailableDetail[] = "bus_unavailable";

/// Milliseconds the watch keeps before U3 first answered its ID.
inline constexpr std::int64_t kNoIdRead =
    std::numeric_limits<std::int64_t>::min();
/// Detail of a charger whose part number could not be read: it was not
/// written, so the charge was not turned off.
inline constexpr char kUnreadChargerDetail[] =
    "not_identified_read_charge_on";
/// Detail of a part that is not a BQ25896: it was not written, so the
/// charge was not turned off.
inline constexpr char kOtherChargerDetail[] =
    "not_identified_part_charge_on";
/// Words before the byte of a present fault of the charger.
inline constexpr char kChargerFaultWords[] = "fault_0x";

/// Digits of the bytes in a detail.
inline constexpr char kUpperHexDigits[] = "0123456789ABCDEF";
/// Bits of one hexadecimal digit.
inline constexpr unsigned kBitsPerHexDigit = 4;
/// Mask of the low hexadecimal digit of a byte.
inline constexpr unsigned kLowHexDigitMask = 0x0F;

/// Detail of a charger that did not acknowledge.
inline constexpr char kNackDetail[] = "nack";
/// Detail of a charger that did not answer in time.
inline constexpr char kTimeoutDetail[] = "timeout";
/// Detail of another part answering at the charger's address.
inline constexpr char kWrongDeviceDetail[] = "wrong_device";
/// Detail of any other failed reading of the charger.
inline constexpr char kBusErrorDetail[] = "bus_error";
/// Detail of a present BAT_FAULT.
inline constexpr char kBatteryFaultDetail[] = "battery_fault";
/// Detail of a present NTC_FAULT.
inline constexpr char kNtcFaultDetail[] = "ntc_fault";


/// Time from the start before the charge of the gauge is valid
/// (MAX17048 p. 10).
inline constexpr core::Delay<core::ms> kGaugeWarmUp{1000};
/// The voltage a VCELL register of 0xFFFF reads as; no cell reaches it.
inline constexpr core::Voltage<core::mV> kGaugeFullScale{5119};
/// A register of the gauge that nothing drove.
inline constexpr std::uint16_t kBlankGaugeRegister = 0xFFFF;

/// Detail of a gauge that does not acknowledge.
inline constexpr char kGaugeAbsentDetail[] = "absent";
/// Detail of a device that answers but is not a MAX17048.
inline constexpr char kNotAGaugeDetail[] = "not_a_gauge";
/// Detail of figures that no cell gives.
inline constexpr char kImplausibleDetail[] = "implausible";
/// Detail of a reading taken before the gauge is ready.
inline constexpr char kWarmingDetail[] = "warming";


/// The parts that U3 may carry: a GD25Q128 or a W25Q128JV.
inline constexpr std::array kU3Parts{storage::FlashPart::Gd25q128,
                                     storage::FlashPart::W25q128jv};

/// Words before the ID of an accepted flash.
inline constexpr char kPassedPartWords[] = "ok ";
/// Words before the ID of a part the board does not know.
inline constexpr char kUnknownPartWords[] = "unknown_part ";
/// Words before the ID of a known part of another socket.
inline constexpr char kWrongPartWords[] = "wrong_part ";
/// Detail of a flash that does not answer.
inline constexpr char kFlashAbsentDetail[] = "absent";
/// Words before the levels of DO in the detail of an absent flash.
inline constexpr char kDoSampleWords[] = " do=";
/// Digits of the bytes of an absent flash.
inline constexpr char kLowerHexDigits[] = "0123456789abcdef";
/// Detail of an exchange that gave no ID.
inline constexpr char kSpiErrorDetail[] = "spi_error";
/// Detail of a good ID that the driver did not take.
inline constexpr char kUnidentifiedDetail[] = "unidentified";
/// Detail of a flash that refuses to be written.
inline constexpr char kWriteProtectedDetail[] = "write_protected";
/// Detail of a filesystem that did not mount or format.
inline constexpr char kVolumeUnavailableDetail[] = "volume_unavailable";
/// Detail of a mounted volume that failed a call.
inline constexpr char kVolumeIoDetail[] = "volume_io";
/// Detail of an ID read again that is not the one of the boot.
inline constexpr char kIdentityChangedDetail[] = "identity_changed";
/// Detail of an ID that could not be read again.
inline constexpr char kReadFailedDetail[] = "read_failed";
/// Detail of a U3 whose volume is being formatted, so it is not read.
inline constexpr char kFormattingDetail[] = "formatting";
/// Words between a detail of U3 and the count of its failed reads.
inline constexpr char kReadErrorsWords[] = " read_errors=";


/// Detail of an EEPROM that gave fewer bytes than asked.
inline constexpr char kShortReadDetail[] = "short_read";


/// Detail of an identifier that reads all FF or all 00.
inline constexpr char kBlankEuiDetail[] = "blank";


/// Time between two reads of the EEPROM identifier, and between two
/// reads of the ID of U3. Three of them fit in the longest age
/// the registry gives these passes.
inline constexpr core::Delay<core::ms> kIdentityRefresh{60000};

}  // namespace diag
