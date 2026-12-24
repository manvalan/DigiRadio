// uses-cert: stamp-file GOLD 23B7-BF96-CA6C-6BBA
/// @file
/// Host tests of the mapping from the raw reset cause to the reset kind.

#include <array>
#include <cstdint>
#include <limits>

#include <gtest/gtest.h>

#include "boot/reset_history.hpp"
#include "boot/reset_reason.hpp"

namespace {

/// One raw reset cause with the reset kind it must map to.
// uses-cert: stamp GOLD 61AB-74AC-6BC1-BA98
struct MappingCase {
    boot::RawResetReason raw;
    boot::ResetKind kind;
};

/// Every raw reset cause with the kind the boot path must see for it.
constexpr std::array kMappingCases = {
    MappingCase{boot::RawResetReason::PowerOn, boot::ResetKind::PowerOn},
    MappingCase{boot::RawResetReason::External, boot::ResetKind::External},
    MappingCase{boot::RawResetReason::Software, boot::ResetKind::Software},
    MappingCase{boot::RawResetReason::Panic, boot::ResetKind::Panic},
    MappingCase{boot::RawResetReason::InterruptWdt,
                boot::ResetKind::Watchdog},
    MappingCase{boot::RawResetReason::TaskWdt, boot::ResetKind::Watchdog},
    MappingCase{boot::RawResetReason::OtherWdt, boot::ResetKind::Watchdog},
    MappingCase{boot::RawResetReason::Brownout, boot::ResetKind::Brownout},
    MappingCase{boot::RawResetReason::DeepSleep,
                boot::ResetKind::DeepSleep},
    MappingCase{boot::RawResetReason::Unknown, boot::ResetKind::Other},
};

}  // namespace

/// Each raw cause is mapped to exactly the kind listed for it.
// uses-cert: stamp GOLD B798-130E-B5C1-6422
TEST(ResetReasonMapping, EveryRawReasonMapsToItsKind)
{
    for (const MappingCase& mapping : kMappingCases) {
        EXPECT_EQ(boot::mapResetReason(mapping.raw), mapping.kind);
    }
}

/// All three watchdog causes count as the one watchdog kind.
// uses-cert: stamp GOLD 7B63-83C4-6B6B-5732
TEST(ResetReasonMapping, EveryWatchdogCauseIsTheWatchdogKind)
{
    EXPECT_EQ(boot::mapResetReason(boot::RawResetReason::InterruptWdt),
              boot::ResetKind::Watchdog);
    EXPECT_EQ(boot::mapResetReason(boot::RawResetReason::TaskWdt),
              boot::ResetKind::Watchdog);
    EXPECT_EQ(boot::mapResetReason(boot::RawResetReason::OtherWdt),
              boot::ResetKind::Watchdog);
}

/// A cause outside the known values is treated as a fault, never as normal.
// uses-cert: stamp GOLD 3953-B21E-F1A4-E118
TEST(ResetReasonMapping, AnUnknownValueIsTreatedAsOther)
{
    const auto unknown = static_cast<boot::RawResetReason>(
        std::numeric_limits<std::uint8_t>::max());
    EXPECT_EQ(boot::mapResetReason(unknown), boot::ResetKind::Other);
}
