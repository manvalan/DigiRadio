// uses-cert: stamp-file GOLD B8A7-3EF7-57C7-05B2
/// @file
/// Values of the host tests of the checks of the board.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"
#include "storage/jedec_id.hpp"

namespace diag_test {

/// Uptime of a first reading.
inline constexpr core::Delay<core::ms> kFirstReadAt{5000};
/// The same uptime as a reading keeps it.
inline constexpr std::uint32_t kFirstReadMs = 5000;
/// Uptime of a later reading.
inline constexpr std::uint32_t kLaterReadMs = 6000;

/// A fault byte of REG0C with BAT_FAULT and an input charge fault.
inline constexpr std::uint8_t kBatteryAndInputFault = 0x18;
/// A fault byte of REG0C with the watchdog and boost faults.
inline constexpr std::uint8_t kWatchdogAndBoostFault = 0xC0;


/// Last uptime at which the gauge is still warming, then the first after.
inline constexpr std::uint32_t kStillWarmingMs = 999;
/// First uptime at which the charge of the gauge is valid.
inline constexpr std::uint32_t kWarmedUpMs = 1000;
/// A cell voltage of a charged battery.
inline constexpr core::Voltage<core::mV> kCellVoltage{3900};
/// The voltage a VCELL register of 0xFFFF reads as.
inline constexpr core::Voltage<core::mV> kBlankCellVoltage{5119};
/// The highest voltage below the full scale.
inline constexpr core::Voltage<core::mV> kBelowFullScale{5118};
/// A SOC register of a charged battery.
inline constexpr std::uint16_t kChargeRegister = 0x5000;
/// A SOC register that reads blank.
inline constexpr std::uint16_t kBlankRegister = 0xFFFF;


/// ID of a GD25Q128.
inline constexpr storage::JedecId kGd25q128Id{0xC8, 0x40, 0x18};
/// ID of a W25Q128JV.
inline constexpr storage::JedecId kW25q128jvId{0xEF, 0x40, 0x18};
/// ID of a W25Q16JW, the part of U7.
inline constexpr storage::JedecId kW25q16jwId{0xEF, 0x60, 0x15};
/// ID of a part that the boards do not carry.
inline constexpr storage::JedecId kStrangerId{0xC2, 0x20, 0x18};
/// Answer with every bit high.
inline constexpr storage::JedecId kHighId{0xFF, 0xFF, 0xFF};
/// Answer with every bit low.
inline constexpr storage::JedecId kLowId{0x00, 0x00, 0x00};


/// Last instant before the second read of the identity is due.
inline constexpr core::Delay<core::ms> kBeforeRefresh{64999};
/// The instant the second read is due, a minute after the first.
inline constexpr core::Delay<core::ms> kAtRefresh{65000};
/// The same instant as a reading keeps it.
inline constexpr std::uint32_t kAtRefreshMs = 65000;
/// One period after the read at kAtRefresh.
inline constexpr core::Delay<core::ms> kAtSecondRefresh{125000};
/// The last instant before a third read is due.
inline constexpr core::Delay<core::ms> kBeforeThird{124999};
/// The same instant as a reading keeps it.
inline constexpr std::uint32_t kBeforeThirdMs = 124999;
/// The instant a third read is due, a minute after the second.
inline constexpr core::Delay<core::ms> kAtThird{125000};
/// The same instant as a reading keeps it.
inline constexpr std::uint32_t kAtThirdMs = 125000;
/// The instant a fourth read is due, a minute after the third.
inline constexpr core::Delay<core::ms> kAtFourth{185000};
/// The same instant as a reading keeps it.
inline constexpr std::uint32_t kAtFourthMs = 185000;
/// The last instant before the second read, as a reading keeps it.
inline constexpr std::uint32_t kBeforeRefreshMs = 64999;
/// Bytes of the fake flash; the probe reads only its ID.
inline constexpr std::size_t kProbeFlashBytes = 4096;

/// Room of a mounted volume.
inline constexpr core::Size<core::bytes> kVolumeTotal{65536};
/// Room taken in it.
inline constexpr core::Size<core::bytes> kVolumeUsed{4096};

}  // namespace diag_test
