// uses-cert: stamp-file GOLD 46A8-535D-D3A5-CE22
/// @file
/// Frames and waits of the recovery of U3, as the safe firmware sends them
/// (safe_mode.cpp, checkExtFlash). This file holds values only.
#pragma once

#include <array>
#include <cstdint>

#include "core/quantity.hpp"
#include "storage/u3_constants.hpp"

namespace storage {

/// One command of one byte and the wait that follows it.
// uses-cert: stamp GOLD 09BE-0D18-6CAC-9500
struct U3Command {
    /// Its opcode.
    std::uint8_t opcode;
    /// The wait after CS rose.
    core::Delay<core::us> wait;
};

/// Sent with all four lines high: leaves QPI and continuous read.
inline constexpr std::array<std::uint8_t, 2> kExitModeFrame{0xFF, 0xFF};

/// Enable Reset.
inline constexpr std::uint8_t kOpResetEnable = 0x66;
/// Reset Device, accepted only right after Enable Reset.
inline constexpr std::uint8_t kOpResetDevice = 0x99;

/// Wait after the pads are taken.
inline constexpr core::Delay<core::us> kClaimWait{50};
/// Wait after a pull is changed, before DO is read.
inline constexpr core::Delay<core::us> kPullWait{200};
/// Wait with CS high between two frames.
inline constexpr core::Delay<core::us> kDeselectWait{10};
/// Wait after the reset; tRST is 30 us.
inline constexpr core::Delay<core::us> kResetWait{100};
/// Wait after the release from deep power-down, by hand.
inline constexpr core::Delay<core::us> kBitBangReleaseWait{50};
/// Half a period of the clock driven by hand.
inline constexpr core::Delay<core::us> kBitBangHalfPeriod{2};

/// Mask of the bit that goes out first.
inline constexpr std::uint8_t kFirstBitMask = 0x80;

/// The commands after kExitModeFrame, in order. None programs or erases.
inline constexpr std::array kRecoveryCommands{
    U3Command{kOpResetEnable, kDeselectWait},
    U3Command{kOpResetDevice, kResetWait},
    U3Command{kOpReleasePowerDown, kBitBangReleaseWait}};

}  // namespace storage
